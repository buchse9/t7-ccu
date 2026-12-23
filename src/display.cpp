#include "display.h"
#include <M5Unified.h>
#include <WiFi.h>
#include "settings.h"
#include "net.h"
#include "keys.h"
#include "ccu.h"
#include "vehicle.h"
#include "version.h"

static M5Canvas canvas(&M5.Display);
static bool     haveCanvas = false;
static String   message;
static uint32_t messageMs = 0;
static bool     displayOn = true, swallow = false;
static uint32_t lastUse = 0;
static const uint8_t PAGES = 3;
static int8_t   pageOverride = -1;   // screenshot of a page other than the shown one
static bool     anonymous = false;   // screenshot: placeholders for WiFi name, IP and password

// efont contains German umlauts
#define F_BIG   (&fonts::efontJA_16)
#define F_SMALL (&fonts::efontJA_12)

static const uint16_t C_BG    = TFT_BLACK;
static const uint16_t C_HEAD  = 0x18E3;
static const uint16_t C_LINE  = 0x31A6;
static const uint16_t C_LABEL = 0x8C71;
static const uint16_t C_OFF   = 0x4208;  // off
static const uint16_t C_IDLE  = 0xA514;  // on, not connected
static const uint16_t C_BUSY  = 0xFE60;  // connecting / partly
static const uint16_t C_OK    = 0x07E0;
static const uint16_t C_BT    = 0x3D9F;

static const char* T(const char* de, const char* en) { return settingsDe() ? de : en; }
// screenshot with simulated motorcycle data (demo): the real state is saved and restored around it
static bool demo = false;
// the display reads through these pointers; a demo screenshot points them at local copies,
// so the shared veh (written by the BLE task) is never touched
static const Vehicle*  V = &veh;
static const KeyStats* K = &keyStats;
static bool dConfigured() { return demo || ccuConfig().addr[0]; }
static bool dLoggedIn() { return demo || ccuLoggedIn(); }
static bool dConnected() { return demo || ccuConnected(); }
static String ssid() { return anonymous ? String(T("MeinWLAN", "MyWiFi")) : WiFi.SSID(); }
static String ip() { return anonymous ? String("192.168.1.50") : netIp(); }

// ---------------- battery ----------------
// The M5PM1 estimates the level from the voltage, which jumps with load (WiFi/BLE bursts, display)
// and while charging → moving average over ~30 s.
static float batLvl = -1, batMv = -1;
static void batUpdate() {
    static uint32_t last = 0;
    if (batLvl >= 0 && millis() - last < 1000) return;
    last = millis();
    float l = M5.Power.getBatteryLevel(), v = M5.Power.getBatteryVoltage();
    if (batLvl < 0) { batLvl = l; batMv = v; return; }
    batLvl += 0.033f * (l - batLvl);
    batMv  += 0.033f * (v - batMv);
}
int batteryLevel() { batUpdate(); return (int)(batLvl + 0.5f); }
int batteryMillivolt() { batUpdate(); return (int)(batMv + 0.5f); }
// the charger toggles when almost full → hold "charging" for 15 s
bool batteryCharging() {
    static uint32_t t = 0;
    if (M5.Power.isCharging() == m5::Power_Class::is_charging) t = millis() | 1;
    return t && millis() - t < 15000;
}

// ---------------- setup ----------------
void displayApply() {
    M5.Display.setRotation(settings.rotation == 2 ? 2 : 0);
    if (haveCanvas) canvas.deleteSprite();
    haveCanvas = canvas.createSprite(M5.Display.width(), M5.Display.height()) != nullptr;
    if (displayOn) M5.Display.setBrightness(settings.brightness);
    lastUse = millis();
}

void displayBegin() {
    auto cfg = M5.config();
    cfg.serial_baudrate = 0;  // Serial is started in main.cpp
    cfg.internal_spk = false;
    cfg.internal_mic = false;
    M5.begin(cfg);
    M5.BtnA.setHoldThresh(800);
    M5.BtnB.setHoldThresh(800);
    canvas.setPsram(true);
    canvas.setColorDepth(16);
    displayApply();
    M5.Display.fillScreen(TFT_BLACK);
    M5.Display.setTextColor(TFT_WHITE);
    M5.Display.setFont(F_BIG);
    M5.Display.drawString("t7-ccu", 8, 8);
    M5.Display.setFont(F_SMALL);
    M5.Display.drawString(FW_VERSION, 8, 30);
}

bool displayButtonAHeld() {
    M5.update();
    return M5.BtnA.isPressed();
}

static void wake() {
    lastUse = millis();
    if (displayOn) return;
    displayOn = true;
    M5.Display.wakeup();
    M5.Display.setBrightness(settings.brightness);
}

static void sleepDisplay() {
    if (!displayOn) return;
    displayOn = false;
    M5.Display.setBrightness(0);
    M5.Display.sleep();
}

void displayMessage(const String& s) {
    message = s;
    messageMs = millis();
    wake();
}

// A (front): short = next page, long = previous page.  B (side): short = mark.
// While the display is off, the first press only wakes it.
static UiEvent buttons() {
    M5.update();
    if (!displayOn && (M5.BtnA.wasPressed() || M5.BtnB.wasPressed())) { wake(); swallow = true; return UI_NONE; }
    if (swallow) {
        if (!M5.BtnA.isPressed() && !M5.BtnB.isPressed() && !M5.BtnA.wasReleased() && !M5.BtnB.wasReleased()) swallow = false;
        return UI_NONE;
    }
    if (M5.BtnA.isPressed() || M5.BtnB.isPressed()) lastUse = millis();
    if (M5.BtnA.wasHold())    { settings.page = (settings.page + PAGES - 1) % PAGES; settingsSave(); return UI_NONE; }
    if (M5.BtnA.wasClicked()) { settings.page = (settings.page + 1) % PAGES; settingsSave(); return UI_NONE; }
    if (M5.BtnB.wasClicked()) return UI_MARK;
    return UI_NONE;
}

// ---------------- icons (16×16, drawn) ----------------
static void iconBluetooth(int x, int y, uint16_t col) {
    auto& c = canvas;
    c.drawWideLine(x + 7, y + 1, x + 7, y + 15, 0.9f, col);
    c.drawWideLine(x + 7, y + 1, x + 11, y + 5, 0.9f, col);
    c.drawWideLine(x + 11, y + 5, x + 3, y + 12, 0.9f, col);
    c.drawWideLine(x + 7, y + 15, x + 11, y + 11, 0.9f, col);
    c.drawWideLine(x + 11, y + 11, x + 3, y + 4, 0.9f, col);
}

static void iconWifi(int x, int y, int bars, uint16_t col) {
    auto& c = canvas;
    int cx = x + 8, cy = y + 15;
    c.fillCircle(cx, cy - 1, 2, bars > 0 ? col : C_OFF);
    c.fillArc(cx, cy, 5, 7, 225, 315, bars >= 1 ? col : C_OFF);
    c.fillArc(cx, cy, 9, 11, 225, 315, bars >= 2 ? col : C_OFF);
    c.fillArc(cx, cy, 13, 15, 225, 315, bars >= 3 ? col : C_OFF);
}

static void iconBike(int x, int y, uint16_t col) {
    auto& c = canvas;
    c.drawCircle(x + 3, y + 12, 3, col);
    c.drawCircle(x + 15, y + 12, 3, col);
    c.drawWideLine(x + 3, y + 12, x + 7, y + 7, 0.7f, col);
    c.drawWideLine(x + 7, y + 7, x + 13, y + 7, 0.9f, col);
    c.drawWideLine(x + 13, y + 7, x + 15, y + 12, 0.7f, col);
    c.drawWideLine(x + 12, y + 7, x + 13, y + 3, 0.6f, col);
    c.drawWideLine(x + 12, y + 3, x + 15, y + 3, 0.6f, col);
    c.fillRect(x + 8, y + 8, 4, 3, col);
}

static void iconTft(int x, int y, uint16_t col) {
    auto& c = canvas;
    c.drawRoundRect(x + 1, y + 2, 16, 12, 2, col);
    c.fillRect(x + 3, y + 4, 12, 8, col);
    c.fillRect(x + 7, y + 14, 4, 2, col);
}

static void iconPower(int cx, int cy, uint16_t col) {
    canvas.fillArc(cx, cy, 5, 6, 300, 600, col);
    canvas.fillRect(cx - 1, cy - 8, 2, 7, col);
}

static void iconPage(int cx, int cy, uint16_t col) {
    canvas.drawRect(cx - 7, cy - 6, 9, 12, col);
    canvas.fillTriangle(cx + 3, cy - 4, cx + 3, cy + 4, cx + 8, cy, col);
}

static void iconFlag(int cx, int cy, uint16_t col) {
    canvas.fillRect(cx - 5, cy - 7, 2, 15, col);
    canvas.fillTriangle(cx - 3, cy - 7, cx - 3, cy + 1, cx + 6, cy - 3, col);
}

// ---------------- helpers ----------------
struct Act { uint32_t last = 0, changed = 0; };
static Act actCcu, actWifi;
static bool active(Act& a, uint32_t counter) {
    if (counter != a.last) { a.last = counter; a.changed = millis(); }
    return a.changed && millis() - a.changed < 250;
}

static int rowY;
static void kv(const char* label, const String& val, uint16_t col = TFT_WHITE) {
    auto& c = canvas;
    c.setFont(F_SMALL);
    c.setTextColor(C_LABEL);
    c.drawString(label, 4, rowY + 2);
    int free = c.width() - 8 - c.textWidth(label) - 6;
    c.setFont(F_BIG);
    bool small = c.textWidth(val) > free;  // too wide next to the label → small font
    if (small) c.setFont(F_SMALL);
    c.setTextColor(col);
    c.drawRightString(val, c.width() - 4, rowY + (small ? 2 : 0));
    rowY += 17;
}

static void line(const String& s, uint16_t col = TFT_WHITE, const lgfx::IFont* f = F_SMALL) {
    canvas.setFont(f);
    canvas.setTextColor(col);
    canvas.drawString(s, 4, rowY);
    rowY += f == F_SMALL ? 15 : 18;
}

static String fmt(const char* f, double v) {
    char b[24];
    snprintf(b, sizeof(b), f, v);
    String s(b);
    if (settingsDe()) s.replace('.', ',');
    return s;
}

static const int ROW_H = 21;
static void connRow(int y, const String& state, uint16_t col, int bt, bool traffic) {
    auto& c = canvas;
    c.setFont(F_SMALL);
    c.setTextColor(col);
    c.drawString(state, 24, y + 4);
    if (bt >= 0) iconBluetooth(c.width() - 32, y + 2, bt ? C_BT : C_OFF);
    if (traffic) c.fillCircle(c.width() - 8, y + 10, 4, C_OK);
    else c.drawCircle(c.width() - 8, y + 10, 4, C_OFF);
}

// ---------------- pages ----------------
static void pageSetup() {  // setup hotspot active
    line(T("Einrichtung", "Setup"), C_BUSY, F_BIG);
    line(T("1. WLAN verbinden:", "1. Join WiFi:"), C_LABEL);
    line("t7-ccu-setup", TFT_WHITE, F_BIG);
    line(T("Passwort:", "Password:"), C_LABEL);
    line(anonymous ? String("**********") : String(settings.devPass), TFT_WHITE, F_BIG);
    line(T("2. Browser öffnen:", "2. Open browser:"), C_LABEL);
    line("http://" + ip(), TFT_WHITE);
}

static void pageSystem() {
    int lvl = batteryLevel();
    kv(T("Akku", "Battery"), String(lvl) + "% " + fmt("%.2fV", batteryMillivolt() / 1000.0) + (batteryCharging() ? "+" : ""),
       lvl < 20 ? TFT_RED : TFT_WHITE);
    bool sta = netConnected();
    kv(T("WLAN", "WiFi"), sta ? ssid() : T("aus", "off"));
    kv(T("Signal", "Signal"), sta ? String(WiFi.RSSI()) + " dBm" : "-");
    kv("IP", sta ? ip() : "-");
    kv(T("Passwort", "Password"), anonymous ? String("**********") : settings.devPass);
    kv("RAM", String(ESP.getFreeHeap() / 1024) + " KB");
    kv("Firmware", FW_VERSION);
}

static void pageBike() {
    if (!dConfigured()) {
        line(T("Motorrad nicht", "Motorcycle not"), C_BUSY, F_BIG);
        line(T("eingerichtet.", "set up yet."), C_BUSY, F_BIG);
        line(T("Webseite öffnen:", "Open the web page:"), C_LABEL);
        line("http://" + ip(), TFT_WHITE);
        line(T("→ Einstellungen", "→ Settings"), C_LABEL);
        return;
    }
    uint16_t col = V->fresh() ? TFT_WHITE : C_IDLE;  // grey = last value (ignition off)
    kv(T("U/min", "rpm"), String(V->rpm), col);
    kv(T("Tempo", "Speed"), String(V->speed) + " km/h  " + (V->gear ? String(V->gear) : String("N")), col);
    kv(T("Kühlwasser", "Coolant"), String(V->coolantC) + " °C", V->coolantC >= 105 ? TFT_RED : col);
    kv(T("Ansaugluft", "Intake air"), String(V->intakeC) + " °C", col);
    kv(T("Batterie", "Battery"), fmt("%.1f V", V->battV), col);
    if (V->dtcCount) kv(T("Fehler", "Fault"), String(V->dtcCount) + " DTC", TFT_RED);
    else kv(T("Gas", "Throttle"), fmt("%.0f %%", V->apsPct), col);
    kv("km", fmt("%.1f", V->odo100m / 10.0), col);
}

static void pageKeys() {
    bool music = V->tftMode == 0x18;
    kv("TFT", music ? T("Musik", "Music") : V->tftMode ? T("andere", "other") : "-", music ? C_OK : C_BUSY);
    static const char* NAME_DE[5] = {"hoch", "runter", "links", "rechts", "OK"};
    static const char* NAME_EN[5] = {"up", "down", "left", "right", "OK"};
    static const char* ARROW[5] = {"↑", "↓", "←", "→", "OK"};
    uint8_t now = demo ? 0 : vehKeysNow();
    for (uint8_t i = 0; i < 5; i++) {
        uint8_t m = 0x80 >> i;
        bool lit = (now & m) || (K->lastBit == m && millis() - K->lastMs < 1500);
        kv(settingsDe() ? NAME_DE[i] : NAME_EN[i], String(ARROW[i]) + "  " + K->presses[i], lit ? C_OK : TFT_WHITE);
    }
}

// ---------------- main drawing ----------------
static void draw(bool push = true) {
    auto& c = canvas;
    const int W = c.width(), H = c.height();
    c.fillScreen(C_BG);

    bool setup = netSetupMode();
    bool configured = dConfigured();
    uint16_t status = setup ? C_BUSY : dLoggedIn() ? C_OK : (dConnected() || ccuBusy()) ? C_BUSY : TFT_BLUE;

    // header
    static const char* TITLE_DE[PAGES] = {"System", "Motorrad", "Lenkertasten"};
    static const char* TITLE_EN[PAGES] = {"System", "Motorcycle", "Keys"};
    uint8_t page = (pageOverride >= 0 ? pageOverride : settings.page) % PAGES;
    c.fillRect(0, 0, W, 18, C_HEAD);
    c.fillRect(0, 18, W, 3, status);
    c.setFont(F_SMALL);
    c.setTextColor(setup ? C_BUSY : TFT_WHITE);
    c.drawString(setup ? T("Einrichtung", "Setup") : settingsDe() ? TITLE_DE[page] : TITLE_EN[page], 3, 3);
    int lvl = batteryLevel();
    c.setTextColor(lvl < 20 ? TFT_RED : C_LABEL);
    c.drawRightString(String(lvl) + "%", W - 3, 3);
    if (!setup)
        for (int i = 0; i < PAGES; i++) {
            int px = W - 44 + i * 7;
            if (i == page) c.fillCircle(px, 9, 2, TFT_WHITE);
            else c.drawCircle(px, 9, 2, C_LABEL);
        }

    // connection rows
    int y = 22;
    {
        uint16_t col = !configured ? C_BUSY : !ccuEnabled() ? C_OFF : dLoggedIn() ? C_OK
                     : (dConnected() || ccuBusy()) ? C_BUSY : C_IDLE;
        String st;
        if (ccuPairState() == PAIR_OPEN) st = T("Kopplung ", "pairing ") + String(ccuPairSecondsLeft()) + " s", col = C_BUSY;
        else if (!configured) st = T("kein Motorrad", "not set up");
        else if (!ccuEnabled()) st = T("aus (für App)", "off (for app)");
        else st = dLoggedIn() ? T("angemeldet", "logged in") : dConnected() ? T("verbunden", "connected")
                : ccuBusy() ? T("verbindet", "connecting") : T("sucht CCU", "searching");
        iconBike(2, y + 2, col);
        connRow(y, st, col, configured ? (int)dConnected() : -1, (demo || active(actCcu, ccuStats().frames)));
    }
    y += ROW_H;
    {
        bool on = dLoggedIn() && V->tSw && millis() - V->tSw < 3000;
        bool music = on && V->tftMode == 0x18;
        uint16_t col = !on ? C_OFF : music ? C_OK : C_BUSY;
        iconTft(2, y + 2, col);
        connRow(y, !on ? String("TFT -") : music ? T("Musikmodus", "music screen") : T("kein Musikmodus", "no music screen"),
                col, -1, K->lastMs && millis() - K->lastMs < 250);
    }
    y += ROW_H;
    {
        bool sta = netConnected();
        int bars = sta ? (WiFi.RSSI() > -60 ? 3 : WiFi.RSSI() > -72 ? 2 : 1) : setup ? 3 : 0;
        uint16_t col = setup ? C_BUSY : sta ? C_OK : C_OFF;
        iconWifi(3, y + 2, bars, col);
        connRow(y, sta ? ssid() : setup ? String("Hotspot") : String(T("getrennt", "disconnected")), col, -1,
                (demo || active(actWifi, netTraffic)));
    }
    y += ROW_H + 1;
    c.drawFastHLine(0, y, W, C_LINE);

    rowY = y + 4;
    if (setup) pageSetup();
    else if (page == 0) pageSystem();
    else if (page == 1) pageBike();
    else pageKeys();

    int fy = H - 26;
    if (message.length() && millis() - messageMs < 5000) {
        c.fillRect(0, fy - 22, W, 18, TFT_NAVY);
        c.setFont(F_SMALL);
        c.setTextColor(TFT_WHITE);
        c.drawCentreString(message, W / 2, fy - 19);
    }

    // footer: symbols where the physical buttons are (power and B swap sides when rotated)
    c.fillRect(0, fy, W, 26, C_HEAD);
    c.drawFastHLine(0, fy, W, C_LINE);
    int xPwr = settings.rotation == 2 ? W - 22 : 22, xB = settings.rotation == 2 ? 22 : W - 22, cy = fy + 10;
    iconPower(xPwr, cy, C_LABEL);
    iconPage(W / 2, cy, TFT_WHITE);
    iconFlag(xB, cy, TFT_WHITE);
    c.setFont(&fonts::Font0);
    c.setTextColor(C_LABEL);
    c.drawCentreString("Reset", xPwr, fy + 18);
    c.drawCentreString(T("Seite", "Page"), W / 2, fy + 18);
    c.drawCentreString(T("Mark", "Mark"), xB, fy + 18);
    if (push) c.pushSprite(0, 0);
}

UiEvent displayLoop() {
    UiEvent e = buttons();
    if (!lastUse) lastUse = millis();
    bool keepOn = netSetupMode() || ccuPairState() == PAIR_OPEN;  // stay on while setting up
    if (displayOn && !keepOn && settings.displayOffS && millis() - lastUse > settings.displayOffS * 1000UL) sleepDisplay();
    if (keepOn) wake();
    static uint32_t last = 0;
    if (displayOn && haveCanvas && millis() - last >= 120) {
        last = millis();
        draw();
    }
    return e;
}

bool displaySnapshot(int page, bool anon, bool sim, void (*sink)(const uint8_t* rgb, size_t len, void* ctx), void* ctx) {
    if (!haveCanvas) return false;
    pageOverride = page >= 0 ? page % PAGES : -1;
    anonymous = anon;
    static Vehicle  demoVeh;
    static KeyStats demoKeys;
    if (sim) {
        demo = true;
        uint32_t now = millis();
        demoVeh = Vehicle();
        demoVeh.tEcu = now; demoVeh.tSw = now; demoVeh.tftMode = 0x18;
        demoVeh.rpm = 4250; demoVeh.speed = 87; demoVeh.gear = 4; demoVeh.coolantC = 92; demoVeh.intakeC = 21;
        demoVeh.battV = 14.1f; demoVeh.apsPct = 38; demoVeh.odo100m = 41237;
        demoKeys = KeyStats();
        uint32_t p[5] = {12, 9, 4, 6, 3};
        for (int i = 0; i < 5; i++) demoKeys.presses[i] = p[i];
        demoKeys.total = 34; demoKeys.lastBit = 0x40; demoKeys.lastMs = now;
        V = &demoVeh;
        K = &demoKeys;
    }
    draw(false);
    V = &veh;
    K = &keyStats;
    demo = false;
    static uint8_t row[3 * 240];
    const int W = canvas.width(), H = canvas.height();
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            auto px = canvas.readPixelRGB(x, y);
            row[3 * x] = px.R8(); row[3 * x + 1] = px.G8(); row[3 * x + 2] = px.B8();
        }
        sink(row, 3 * W, ctx);
    }
    pageOverride = -1;
    anonymous = false;
    return true;
}
int displayWidth() { return canvas.width(); }
int displayHeight() { return canvas.height(); }
