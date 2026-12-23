// BLE central to the Yamaha CCU (Nordic UART): connect, 0xAA login, 0xA6 heartbeat, phone emulation.
#include "ccu.h"
#include "ice2.h"
#include "vehicle.h"
#include <BLEDevice.h>
#include <esp_gap_ble_api.h>
#include <esp_random.h>
#include <time.h>

static const char* SVC_UART = "6e400001-b5a3-f393-e0a9-e50e24dcca9e";
static const char* CHR_RX   = "6e400002-b5a3-f393-e0a9-e50e24dcca9e";  // app → CCU
static const char* CHR_TX   = "6e400003-b5a3-f393-e0a9-e50e24dcca9e";  // CCU → app
static const uint32_t HEARTBEAT_MS = 1100;

CcuConfig::CcuConfig(const char* a, const char* i, const char* p) {
    strlcpy(addr, a ? a : "", sizeof(addr));
    for (char* c = addr; *c; c++) *c = tolower(*c);
    strlcpy(id, i ? i : "", sizeof(id));
    strlcpy(passkey, p ? p : "", sizeof(passkey));
}

static CcuConfig cfg;
static portMUX_TYPE cfgMux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool cfgChanged = false;

static BLEClient*               client = nullptr;
static BLERemoteCharacteristic* rx = nullptr;
static volatile bool authDone = false;
static volatile bool connected = false, loggedIn = false, enabled = true, raw = false, phone = true, busy = false;
static volatile uint32_t frames = 0, bad = 0, dropped = 0, logins = 0, scans = 0, scanDevs = 0, seenCnt = 0;
static uint8_t  hbCounter = 0, authCounter = 0, mediaCounter = 0, naviCounter = 0;
static uint32_t lastAuth = 0;
static volatile uint32_t lastFrame = 0, connStart = 0;
static volatile uint32_t pairUntil = 0;
static volatile CcuPairState pairState = PAIR_IDLE;
RTC_NOINIT_ATTR static volatile uint32_t diagStep;
#define STEP(n) (diagStep = (n))

static const int MAX_DEV = 4;
static CcuDevice devices[MAX_DEV];
static portMUX_TYPE devMux = portMUX_INITIALIZER_UNLOCKED;

struct Frame { uint16_t len; uint8_t d[160]; };
struct Msg { char s[120]; };
static QueueHandle_t qFrames, qMsg;
static CcuLogFn logFn = nullptr;

static void msg(const String& s) {
    Msg m;
    strlcpy(m.s, s.c_str(), sizeof(m.s));
    xQueueSend(qMsg, &m, 0);
}

static bool pairOpen() { return pairState == PAIR_OPEN && (int32_t)(pairUntil - millis()) > 0; }

class ClientCB : public BLEClientCallbacks {
    void onConnect(BLEClient*) override { connected = true; authDone = false; }
    void onDisconnect(BLEClient*) override {
        connected = false;
        loggedIn = false;
        busy = false;
        rx = nullptr;
        veh.keys = 0;
        msg("disconnected");
    }
} clientCB;

// The CCU requests a bond right after connecting. The Arduino library does not tell which peer asks,
// so a request counts as the CCU's while the CCU is connected but not yet encrypted. It is accepted only
// while the pairing window is open; with an existing bond the link encrypts without asking.
class SecCB : public BLESecurityCallbacks {
    uint32_t onPassKeyRequest() override { return 0; }
    void onPassKeyNotify(uint32_t) override {}
    bool onConfirmPIN(uint32_t) override { return true; }
    bool onSecurityRequest() override {
        bool ccuPending = connected && !authDone;
        bool ok = ccuPending && pairOpen();
        msg(String("pairing request ") + (ok ? "accepted" : ccuPending ? "refused (pairing window closed)" : "refused (unknown peer)"));
        return ok;
    }
    void onAuthenticationComplete(esp_ble_auth_cmpl_t r) override {
        String a = BLEAddress(r.bd_addr).toString().c_str();
        bool isCcu = a.equalsIgnoreCase(cfg.addr);
        if (!isCcu) return;
        authDone = r.success;
        if (r.success && pairState == PAIR_OPEN) pairState = PAIR_DONE;
        msg(String("encryption ") + (r.success ? "ok" : "failed, reason 0x" + String(r.fail_reason, HEX)));
    }
} secCB;

// Decode directly in the BT task (short, no allocation)
static void onNotify(BLERemoteCharacteristic*, uint8_t* d, size_t n, bool) {
    lastFrame = millis();
    int id = ice2Decode(d, n);
    if (id < 0) { bad++; return; }
    frames++;
    if (id == 0x5A && n >= 6 && d[5] == 1 && !loggedIn) {
        loggedIn = true;
        logins++;
        msg("logged in, data streaming");
    }
    if (raw) {
        Frame f;
        f.len = n > sizeof(f.d) ? sizeof(f.d) : n;
        memcpy(f.d, d, f.len);
        if (xQueueSend(qFrames, &f, 0) != pdTRUE) dropped++;
    }
}

static bool write(const uint8_t* d, size_t n) {
    if (!rx) return false;
    rx->writeValue((uint8_t*)d, n, true);
    return true;
}

static void sendAuth() {
    uint8_t data[53], f[64];
    memset(data, '0', 20);
    memcpy(data, cfg.id, strnlen(cfg.id, 14));
    memcpy(data + 14, cfg.passkey, strnlen(cfg.passkey, 6));
    static const char* H = "0123456789abcdef";
    for (int i = 0; i < 32; i++) data[20 + i] = H[esp_random() & 15];  // phone UUID, random per login
    data[52] = 1;
    size_t n = ice2Build(0xAA, 0x7F00, data, sizeof(data), authCounter++, f);
    write(f, n);
}

static void sendHeartbeat() {
    static const uint8_t data[2] = {0x08, 0x00};
    uint8_t f[16];
    size_t n = ice2Build(0xA6, 0x058B, data, 2, hbCounter++, f);
    write(f, n);
}

// Phone emulation: without 0x62/0x60 the TFT greys out
// the music and navi screens, and only the music screen reports the handlebar keys.
static void utf16(uint8_t* dst, size_t cap, const char* s) {
    memset(dst, 0, cap);
    for (size_t i = 0; s[i] && 2 * i + 1 < cap; i++) dst[2 * i + 1] = (uint8_t)s[i];  // UTF-16BE, ASCII only
}

static bool sendMedia() {
    time_t now = time(nullptr);
    if (now < 1700000000) return false;  // no valid time yet: rather send nothing than set a wrong TFT clock
    struct tm t;
    localtime_r(&now, &t);
    uint8_t f[160], d[30];
    size_t p = ice2Begin(0x62, 7, f);
    uint8_t a[8] = {(uint8_t)((t.tm_year + 1900) >> 8), (uint8_t)(t.tm_year + 1900), (uint8_t)(t.tm_mon + 1),
                    (uint8_t)t.tm_mday, (uint8_t)t.tm_hour, (uint8_t)t.tm_min, (uint8_t)t.tm_sec, 100 << 1};
    p = ice2Add(f, p, 0x058A, a, 8);  // date/time, phone battery 100 %
    static const uint8_t b[8] = {0, 0, 0, 0x55, 0x55, 0x55, 0x55, 0};
    p = ice2Add(f, p, 0x058B, b, 8);  // no notifications, no headset
    utf16(d, 30, "t7-ccu"); p = ice2Add(f, p, 0x059A, d, 30);  // artist
    utf16(d, 30, "");       p = ice2Add(f, p, 0x059B, d, 30);  // album
    utf16(d, 30, "");       p = ice2Add(f, p, 0x059C, d, 30);  // title
    static const uint8_t s[8] = {0, 0, 0, 0x55, 0xFF, 0xFF, 0xFF, 0xFF};
    p = ice2Add(f, p, 0x059D, s, 8);
    static const uint8_t q[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    p = ice2Add(f, p, 0x059E, q, 8);
    p = ice2End(f, p, mediaCounter++);
    return write(f, p);
}

// Navi "no route", like Y-Connect without guidance
static void sendNaviIdle() {
    uint8_t f[128], d[61];
    size_t p = ice2Begin(0x60, 5, f);
    static const uint8_t n92[8] = {0, 0xFF, 0, 0, 0xFF, 0, 0, 0};
    p = ice2Add(f, p, 0x0592, n92, 8);
    static const uint8_t n93[8] = {0};
    p = ice2Add(f, p, 0x0593, n93, 8);
    static const uint8_t n94[8] = {63 << 2, 0xFF, 0x00, 64 << 1, 0x55, 0x55, 0x55, 0x55};
    p = ice2Add(f, p, 0x0594, n94, 8);
    memset(d, 0, sizeof(d));
    p = ice2Add(f, p, 0x0595, d, 61);
    static const uint8_t n98[8] = {0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55};
    p = ice2Add(f, p, 0x0598, n98, 8);
    p = ice2End(f, p, naviCounter++);
    write(f, p);
}

// Asynchronous scan with its own timeout: the blocking Arduino scan can hang forever
static volatile bool scanDone = false;
static void onScanDone(BLEScanResults) { scanDone = true; }

static void rememberDevice(BLEAdvertisedDevice& d) {
    if (!d.haveName()) return;
    std::string name = d.getName();
    if (name.rfind("YCCU_", 0) != 0) return;
    String a = d.getAddress().toString().c_str();
    portENTER_CRITICAL(&devMux);
    int slot = -1, oldest = 0;
    for (int i = 0; i < MAX_DEV; i++) {
        if (a.equalsIgnoreCase(devices[i].addr)) { slot = i; break; }
        if (devices[i].seenMs < devices[oldest].seenMs) oldest = i;
    }
    if (slot < 0) slot = oldest;
    strlcpy(devices[slot].name, name.c_str(), sizeof(devices[slot].name));
    strlcpy(devices[slot].addr, a.c_str(), sizeof(devices[slot].addr));
    devices[slot].rssi = d.getRSSI();
    devices[slot].seenMs = millis() | 1;
    portEXIT_CRITICAL(&devMux);
}

// Scans ~3 s. Active scanning (names) only while discovering; otherwise passive and light on airtime,
// because WiFi shares the antenna.
static bool scanForCcu() {
    bool discover = !cfg.addr[0] || pairOpen();
    BLEScan* s = BLEDevice::getScan();
    s->setActiveScan(discover);
    s->setInterval(160);
    s->setWindow(discover ? 80 : 30);
    scanDone = false;
    if (!s->start(3, onScanDone, false)) { delay(1000); return false; }
    uint32_t t0 = millis();
    while (!scanDone && millis() - t0 < 5000) delay(50);
    if (!scanDone) { s->stop(); msg("scan hung, stopped"); }
    BLEScanResults r = s->getResults();
    bool seen = false;
    scans++;
    scanDevs = r.getCount();
    for (int i = 0; i < r.getCount(); i++) {
        BLEAdvertisedDevice d = r.getDevice(i);
        rememberDevice(d);
        if (cfg.addr[0] && String(d.getAddress().toString().c_str()).equalsIgnoreCase(cfg.addr)) seen = true;
    }
    s->clearResults();
    if (seen) seenCnt++;
    return seen;
}

static bool connectAndLogin() {
    if (!client) {
        client = BLEDevice::createClient();
        client->setClientCallbacks(&clientCB);
    }
    STEP(20);
    msg("connecting");
    if (!client->connect(BLEAddress(cfg.addr), BLE_ADDR_TYPE_RANDOM)) { msg("connect failed"); return false; }
    // The CCU accepts the CCCD subscription and the login only after encryption
    for (int i = 0; i < 100 && connected && !authDone; i++) delay(50);
    if (!authDone) { msg("no encryption (not paired? open the pairing window)"); client->disconnect(); return false; }
    STEP(21);
    client->setMTU(160);  // 0x6C is 143 bytes long
    STEP(22);
    BLERemoteService* svc = client->getService(SVC_UART);
    if (!svc) { msg("UART service missing"); client->disconnect(); return false; }
    BLERemoteCharacteristic* tx = svc->getCharacteristic(CHR_TX);
    rx = svc->getCharacteristic(CHR_RX);
    if (!tx || !rx) { msg("characteristics missing"); client->disconnect(); return false; }
    STEP(23);
    tx->registerForNotify(onNotify);
    delay(200);
    STEP(24);
    sendAuth();
    lastAuth = millis();
    STEP(25);
    msg("login sent");
    return true;
}

static void dropLink() {
    busy = false;
    if (client && connected) client->disconnect();
    delay(500);
    connected = false;
    loggedIn = false;
    rx = nullptr;
}

static void task(void*) {
    uint32_t lastHb = 0, lastNavi = 0;
    for (;;) {
        if (pairState == PAIR_OPEN && !pairOpen()) { pairState = PAIR_TIMEOUT; msg("pairing window closed (timeout)"); }
        if (cfgChanged) { cfgChanged = false; if (connected) { msg("configuration changed, reconnecting"); dropLink(); } }
        if (!enabled) {
            if (connected) dropLink();
            delay(500);
            continue;
        }
        if (!connected) {
            STEP(10);
            bool seen = scanForCcu();
            STEP(11);
            if (!seen) { busy = false; delay(pairOpen() || !cfg.addr[0] ? 300 : 2000); continue; }
            busy = true;
            connStart = millis();
            if (!connectAndLogin()) { busy = false; delay(1000); }
            continue;
        }
        // At ignition off Bluedroid does not always report the disconnect: 15 s without frames = gone;
        // connected but not logged in after 30 s = stuck
        bool stale = loggedIn && millis() - lastFrame > 15000;
        bool stuck = !loggedIn && millis() - connStart > 30000;
        if (stale || stuck) {
            msg(stale ? "no data for 15 s, disconnecting" : "not logged in after 30 s, disconnecting");
            dropLink();
            continue;
        }
        if (!loggedIn && rx && millis() - lastAuth > 3000) {
            lastAuth = millis();
            sendAuth();
            msg("login repeated");
        }
        if (loggedIn && millis() - lastHb >= HEARTBEAT_MS) {
            lastHb = millis();
            sendHeartbeat();
            if (phone) {
                delay(30);
                sendMedia();
                if (!lastNavi || millis() - lastNavi > 60000UL) { lastNavi = millis(); delay(30); sendNaviIdle(); }
            }
        }
        delay(50);
    }
}

void ccuSetLogger(CcuLogFn fn) { logFn = fn; }

static void logOut(const String& s) {
    if (logFn) logFn(s);
    else Serial.println(s);
}

void ccuBegin(const CcuConfig& c) {
    cfg = c;
    qFrames = xQueueCreate(2, sizeof(Frame));
    qMsg    = xQueueCreate(8, sizeof(Msg));
    BLEDevice::setMTU(160);
    BLESecurity* sec = new BLESecurity();
    sec->setAuthenticationMode(ESP_LE_AUTH_REQ_SC_BOND);
    sec->setCapability(ESP_IO_CAP_NONE);
    sec->setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
    sec->setRespEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
    BLEDevice::setSecurityCallbacks(&secCB);
    if (esp_reset_reason() == ESP_RST_POWERON) diagStep = 0;
    xTaskCreatePinnedToCore(task, "ccu", 6144, nullptr, 1, nullptr, 1);
}

void ccuSetConfig(const CcuConfig& c) {
    portENTER_CRITICAL(&cfgMux);
    cfg = c;
    portEXIT_CRITICAL(&cfgMux);
    cfgChanged = true;
}

CcuConfig ccuConfig() { return cfg; }

void ccuLoop() {
    Msg m;
    while (xQueueReceive(qMsg, &m, 0) == pdTRUE) logOut(String("CCU ") + m.s);
    Frame f;
    for (int i = 0; i < 4 && xQueueReceive(qFrames, &f, 0) == pdTRUE; i++) {
        String s = "FRM len=" + String(f.len) + " data=";
        for (int k = 0; k < f.len; k++) { char h[3]; snprintf(h, sizeof(h), "%02x", f.d[k]); s += h; }
        logOut(s);
    }
}

void ccuEnable(bool on) { enabled = on; }
bool ccuEnabled() { return enabled; }
void ccuPhoneEmulation(bool on) { phone = on; }
bool ccuPhoneEmulationOn() { return phone; }
void ccuRaw(bool on) { raw = on; }

void ccuPairWindow(uint16_t seconds) {
    pairUntil = millis() + seconds * 1000UL;
    pairState = seconds ? PAIR_OPEN : PAIR_IDLE;
    msg(seconds ? "pairing window open for " + String(seconds) + " s" : String("pairing window closed"));
}

CcuPairState ccuPairState() { return pairState; }

uint16_t ccuPairSecondsLeft() {
    if (!pairOpen()) return 0;
    return (pairUntil - millis()) / 1000;
}

bool ccuForget() {
    if (!cfg.addr[0]) return false;
    esp_bd_addr_t a;
    BLEAddress ba(cfg.addr);
    memcpy(a, *ba.getNative(), sizeof(a));
    if (connected) dropLink();
    return esp_ble_remove_bond_device(a) == ESP_OK;
}

bool ccuConnected() { return connected; }
bool ccuLoggedIn() { return loggedIn; }
bool ccuBusy() { return busy || connected; }

int ccuDevices(CcuDevice* out, int max) {
    int n = 0;
    portENTER_CRITICAL(&devMux);
    for (int i = 0; i < MAX_DEV && n < max; i++)
        if (devices[i].seenMs && millis() - devices[i].seenMs < 60000) out[n++] = devices[i];
    portEXIT_CRITICAL(&devMux);
    return n;
}

CcuStats ccuStats() { return {frames, bad, dropped, logins, scans, scanDevs, seenCnt}; }

String ccuStatus() {
    return String("ccu=") + (enabled ? "on" : "off") + " configured=" + (cfg.addr[0] ? 1 : 0) +
           " connected=" + (int)connected + " logged_in=" + (int)loggedIn + " frames=" + frames + " bad=" + bad +
           " logins=" + logins + " scans=" + scans + " seen=" + seenCnt + " pair=" + (int)pairState +
           " phone=" + (phone ? 1 : 0) + " time=" + (time(nullptr) > 1700000000 ? "ok" : "missing");
}

uint32_t ccuDiagStep() { return diagStep; }
