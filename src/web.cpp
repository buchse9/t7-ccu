#include "web.h"
#include <WebServer.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include "settings.h"
#include "net.h"
#include "log.h"
#include "keys.h"
#include "display.h"
#include "ccu.h"
#include "vehicle.h"
#include "version.h"
#include "web_page.h"

static WebServer srv(80);
static uint32_t rebootAt = 0;

static void sendJson(int code, JsonDocument& doc) {
    String s;
    serializeJson(doc, s);
    srv.sendHeader("Cache-Control", "no-store");
    srv.send(code, "application/json", s);
}

static void sendOk(bool ok = true, const char* err = nullptr) {
    JsonDocument d;
    d["ok"] = ok;
    if (err) d["error"] = err;
    sendJson(ok ? 200 : 400, d);
}

static bool authorized() {
    netTraffic++;
    if (srv.header("X-Password") == settings.devPass) return true;
    JsonDocument d;
    d["ok"] = false;
    d["error"] = "password";
    sendJson(401, d);
    return false;
}

static bool body(JsonDocument& d) {
    if (deserializeJson(d, srv.arg("plain")) != DeserializationError::Ok) { sendOk(false, "json"); return false; }
    return true;
}

// GET /api/screen?page=0..2&anon=1&demo=1 → the display as a BMP (24 bit, top-down)
static void bmpRow(const uint8_t* rgb, size_t len, void*) {
    static uint8_t out[3 * 240 + 4];
    size_t n = 0;
    for (size_t i = 0; i + 2 < len; i += 3) { out[n++] = rgb[i + 2]; out[n++] = rgb[i + 1]; out[n++] = rgb[i]; }
    while (n % 4) out[n++] = 0;
    srv.sendContent((const char*)out, n);
}

static void put32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = v >> (8 * i); }

static void handleScreen() {
    if (!authorized()) return;
    int page = srv.hasArg("page") ? srv.arg("page").toInt() : -1;
    bool anon = srv.arg("anon") == "1", sim = srv.arg("demo") == "1";
    const int W = displayWidth(), H = displayHeight(), stride = (3 * W + 3) & ~3;
    uint8_t h[54] = {'B', 'M'};
    put32(h + 2, 54 + stride * H);
    put32(h + 10, 54);
    put32(h + 14, 40);
    put32(h + 18, W);
    put32(h + 22, (uint32_t)-H);  // negative height = rows top-down
    h[26] = 1; h[28] = 24;
    put32(h + 34, stride * H);
    srv.setContentLength(54 + stride * H);
    srv.sendHeader("Cache-Control", "no-store");
    srv.send(200, "image/bmp", "");
    srv.sendContent((const char*)h, sizeof(h));
    displaySnapshot(page, anon, sim, bmpRow, nullptr);
}

static float trimPct(uint8_t v) { return (v - 128) * 100.0f / 128; }

static void handleStatus() {
    netTraffic++;
    JsonDocument d;
    d["fw"] = FW_VERSION;
    d["up"] = millis() / 1000;
    d["reset"] = logResetReason();
    d["lang"] = settings.lang;

    CcuConfig cfg = ccuConfig();
    CcuStats st = ccuStats();
    JsonObject c = d["ccu"].to<JsonObject>();
    c["configured"] = (bool)cfg.addr[0];
    c["name"] = cfg.id[0] ? String("YCCU_") + cfg.id : String("");
    c["enabled"] = ccuEnabled();
    c["phone"] = ccuPhoneEmulationOn();
    c["connected"] = ccuConnected();
    c["logged_in"] = ccuLoggedIn();
    c["busy"] = ccuBusy();
    c["frames"] = st.frames;
    c["pair"] = (int)ccuPairState();
    c["pair_left"] = ccuPairSecondsLeft();

    bool tftOn = ccuLoggedIn() && veh.tSw && millis() - veh.tSw < 3000;
    JsonObject t = d["tft"].to<JsonObject>();
    t["active"] = tftOn;
    t["music"] = tftOn && veh.tftMode == 0x18;
    t["mode"] = veh.tftMode;

    JsonObject w = d["wifi"].to<JsonObject>();
    w["sta"] = netConnected();
    w["setup"] = netSetupMode();
    w["ssid"] = netConnected() ? WiFi.SSID() : String(settings.wifiSsid);
    w["rssi"] = netConnected() ? WiFi.RSSI() : 0;
    w["ip"] = netIp();
    w["act"] = netTraffic;

    JsonObject y = d["sys"].to<JsonObject>();
    y["heap"] = ESP.getFreeHeap();
    y["minheap"] = ESP.getMinFreeHeap();
    y["psram"] = ESP.getFreePsram();
    y["app"] = ESP.getSketchSize();
    y["appmax"] = ESP.getFreeSketchSpace();
    y["battery"] = batteryLevel();
    y["mv"] = batteryMillivolt();
    y["charging"] = batteryCharging();
    y["brightness"] = settings.brightness;
    y["display_off"] = settings.displayOffS;
    y["rotation"] = settings.rotation;
    y["tz"] = settings.tz;

    JsonObject v = d["veh"].to<JsonObject>();
    v["fresh"] = veh.fresh();
    v["age_ms"] = veh.tEcu ? millis() - veh.tEcu : 0;
    v["rpm"] = veh.rpm;
    v["kmh"] = veh.speed;
    v["gear"] = veh.gear;
    v["mode"] = veh.mode;
    v["km"] = veh.odo100m / 10.0;
    v["engine_s"] = veh.rpm && veh.engineOnMs ? (millis() - veh.engineOnMs) / 1000 : 0;
    v["coolant"] = veh.coolantC;
    v["intake"] = veh.intakeC;
    v["batt"] = veh.battV;
    v["load"] = veh.loadPct;
    v["ign"] = veh.ignDeg;
    v["inj_ms"] = veh.injMs;
    v["isc"] = veh.iscPct;
    v["grip"] = veh.apsPct;
    v["throttle"] = veh.throttlePct;
    v["aps_v"] = veh.apsV;
    v["tps_v"] = veh.tpsV;
    v["map1"] = veh.mapKpa;
    v["map2"] = veh.map2Kpa;
    v["baro"] = veh.baroKpa;
    v["tilt_v"] = veh.tiltV;
    v["o2_1"] = veh.o2V1;
    v["o2_2"] = veh.o2V2;
    v["o2_ctrl"] = veh.o2CtrlPct;
    v["trim_s1"] = trimPct(veh.trimS1);
    v["trim_l1"] = trimPct(veh.trimL1);
    v["trim_s2"] = trimPct(veh.trimS2);
    v["trim_l2"] = trimPct(veh.trimL2);
    v["fuel_sys"] = veh.fuelSys;
    v["sec_air"] = veh.secAir;
    v["sw"] = veh.sw;
    v["dtc_count"] = veh.dtcCount;
    v["dtc"] = veh.dtc;
    v["ecu_info"] = veh.t6A != 0;
    v["vin"] = veh.vin;
    v["ecu_sw"] = veh.ecuSw;
    v["ecu_model"] = veh.ecuModel;
    v["ecu_s"] = veh.ecuOnS;
    v["ign_cycles"] = veh.ignCycles;
    v["km_mil"] = veh.kmSinceMil;
    v["time_mil"] = veh.timeSinceMil;
    v["f701"] = veh.f701 / 100.0;
    v["f702"] = veh.f702 / 100.0;

    JsonObject k = d["keys"].to<JsonObject>();
    k["total"] = keyStats.total;
    JsonArray list = k["list"].to<JsonArray>();
    uint8_t now = vehKeysNow();
    for (uint8_t i = 0; i < 5; i++) {
        uint8_t m = 0x80 >> i;
        JsonObject e = list.add<JsonObject>();
        e["name"] = vehKeyName(m);
        e["bit"] = m;
        e["down"] = (bool)(now & m);
        e["count"] = keyStats.presses[i];
    }
    sendJson(200, d);
}

static void handleLog() {
    netTraffic++;
    srv.sendHeader("Cache-Control", "no-store");
    srv.send(200, "application/json", String("{\"lines\":") + logJson() + "}");
}

static void handleScan() {
    if (!authorized()) return;
    CcuDevice dev[4];
    int n = ccuDevices(dev, 4);
    JsonDocument d;
    JsonArray a = d["devices"].to<JsonArray>();
    for (int i = 0; i < n; i++) {
        JsonObject o = a.add<JsonObject>();
        o["name"] = dev[i].name;
        o["addr"] = dev[i].addr;
        o["rssi"] = dev[i].rssi;
    }
    d["pair"] = (int)ccuPairState();
    d["pair_left"] = ccuPairSecondsLeft();
    sendJson(200, d);
}

// {} → open the window (search). {"addr","name","passkey"} → save the CCU and keep the window open.
static void handlePair() {
    if (!authorized()) return;
    JsonDocument d;
    if (!body(d)) return;
    const char* addr = d["addr"] | "";
    if (addr[0]) {
        String name = d["name"] | "";
        String pk = d["passkey"] | "";
        if (!name.startsWith("YCCU_") || name.length() != 5 + 14) { sendOk(false, "name"); return; }
        if (pk.length() && (pk.length() != 6)) { sendOk(false, "passkey"); return; }
        strlcpy(settings.ccuAddr, addr, sizeof(settings.ccuAddr));
        strlcpy(settings.ccuId, name.c_str() + 5, sizeof(settings.ccuId));
        strlcpy(settings.ccuPass, pk.length() ? pk.c_str() : "000000", sizeof(settings.ccuPass));
        settings.ccuEnabled = true;
        settingsSave();
        ccuSetConfig(CcuConfig(settings.ccuAddr, settings.ccuId, settings.ccuPass));
        ccuEnable(true);
        logLine("INFO CCU set up: " + name);
    }
    ccuPairWindow(d["seconds"] | 120);
    sendOk();
}

static void handlePairStop() {
    if (!authorized()) return;
    ccuPairWindow(0);
    sendOk();
}

static void handleForget() {
    if (!authorized()) return;
    bool removed = ccuForget();
    settings.ccuAddr[0] = settings.ccuId[0] = settings.ccuPass[0] = 0;
    settingsSave();
    ccuSetConfig(CcuConfig());
    logLine(String("INFO CCU forgotten") + (removed ? "" : " (no bond found)"));
    sendOk();
}

static void handleSettings() {
    if (!authorized()) return;
    JsonDocument d;
    if (!body(d)) return;
    if (d["lang"].is<const char*>()) strlcpy(settings.lang, strcmp(d["lang"], "en") == 0 ? "en" : "de", sizeof(settings.lang));
    if (d["ccu_enabled"].is<bool>()) { settings.ccuEnabled = d["ccu_enabled"]; ccuEnable(settings.ccuEnabled); }
    if (d["phone"].is<bool>()) { settings.phoneEmulation = d["phone"]; ccuPhoneEmulation(settings.phoneEmulation); }
    if (d["brightness"].is<int>()) settings.brightness = constrain((int)d["brightness"], 5, 255);
    if (d["display_off"].is<int>()) settings.displayOffS = constrain((int)d["display_off"], 0, 3600);
    if (d["rotation"].is<int>()) settings.rotation = (int)d["rotation"] == 2 ? 2 : 0;
    if (d["tz"].is<const char*>() && strlen(d["tz"]) > 2 && strlen(d["tz"]) < sizeof(settings.tz)) {
        strlcpy(settings.tz, d["tz"], sizeof(settings.tz));
        netApplyTimezone();
    }
    settingsSave();
    displayApply();
    sendOk();
}

static void handleWifi() {
    if (!authorized()) return;
    JsonDocument d;
    if (!body(d)) return;
    String ssid = d["ssid"] | "";
    if (!ssid.length()) { sendOk(false, "ssid"); return; }
    strlcpy(settings.wifiSsid, ssid.c_str(), sizeof(settings.wifiSsid));
    strlcpy(settings.wifiPass, d["pass"] | "", sizeof(settings.wifiPass));
    settingsSave();
    logLine("INFO WiFi saved, restarting");
    sendOk();
    rebootAt = millis() + 1500;
}

static void handlePassword() {
    if (!authorized()) return;
    JsonDocument d;
    if (!body(d)) return;
    String pw = d["new"] | "";
    if (pw.length() < 8 || pw.length() > 16) { sendOk(false, "length"); return; }
    strlcpy(settings.devPass, pw.c_str(), sizeof(settings.devPass));
    settingsSave();
    logLine("INFO device password changed, restarting");
    sendOk();
    rebootAt = millis() + 1500;
}

void webBegin() {
    static const char* hdr[] = {"X-Password"};
    srv.collectHeaders(hdr, 1);
    srv.on("/", HTTP_GET, [] {
        netTraffic++;
        srv.sendHeader("Cache-Control", "no-store");
        srv.send_P(200, "text/html; charset=utf-8", WEB_PAGE);
    });
    srv.on("/api/status", HTTP_GET, handleStatus);
    srv.on("/api/log", HTTP_GET, handleLog);
    srv.on("/api/login", HTTP_POST, [] { if (authorized()) sendOk(); });
    srv.on("/api/scan", HTTP_GET, handleScan);
    srv.on("/api/pair", HTTP_POST, handlePair);
    srv.on("/api/pair/stop", HTTP_POST, handlePairStop);
    srv.on("/api/forget", HTTP_POST, handleForget);
    srv.on("/api/settings", HTTP_POST, handleSettings);
    srv.on("/api/wifi", HTTP_POST, handleWifi);
    srv.on("/api/password", HTTP_POST, handlePassword);
    srv.on("/api/screen", HTTP_GET, handleScreen);
    srv.on("/api/reboot", HTTP_POST, [] {
        if (!authorized()) return;
        sendOk();
        rebootAt = millis() + 1000;
    });
    srv.onNotFound([] {
        if (netSetupMode()) {  // captive portal: send every request to the page
            srv.sendHeader("Location", "http://" + netIp() + "/");
            srv.send(302, "text/plain", "");
        } else srv.send(404, "text/plain", "not found");
    });
    srv.begin();
}

void webLoop() {
    srv.handleClient();
    if (rebootAt && (int32_t)(millis() - rebootAt) > 0) ESP.restart();
}
