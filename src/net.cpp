#include "net.h"
#include "settings.h"
#include "log.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <DNSServer.h>

const char* HOSTNAME = "t7-ccu";
volatile uint32_t netTraffic = 0;

static bool setupMode = false;
static DNSServer dns;

static void startSetupHotspot() {
    setupMode = true;
    WiFi.mode(WIFI_AP);
    WiFi.softAP("t7-ccu-setup", settings.devPass);  // password = device password (shown on the display)
    dns.start(53, "*", WiFi.softAPIP());            // captive portal: every name points to the stick
    logLine("INFO setup hotspot t7-ccu-setup, http://" + WiFi.softAPIP().toString());
}

static bool startStation() {
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(HOSTNAME);
    WiFi.setSleep(true);  // required with WiFi and Bluetooth at the same time
    WiFi.begin(settings.wifiSsid, settings.wifiPass);
    for (int i = 0; i < 80 && WiFi.status() != WL_CONNECTED; i++) delay(250);
    WiFi.setAutoReconnect(true);
    return WiFi.status() == WL_CONNECTED;
}

void netBegin(bool forceSetup) {
    if (forceSetup || !settings.wifiSsid[0]) startSetupHotspot();
    else if (startStation()) logLine("INFO WiFi " + WiFi.localIP().toString());
    else logLine("INFO WiFi not reachable, retrying in the background");

    configTzTime(settings.tz, "pool.ntp.org");  // clock for the TFT (phone emulation)
    MDNS.begin(HOSTNAME);
    MDNS.addService("http", "tcp", 80);
    ArduinoOTA.setHostname(HOSTNAME);
    ArduinoOTA.setPassword(settings.devPass);
    ArduinoOTA.onStart([] { logLine("INFO OTA update started"); });
    ArduinoOTA.onError([](ota_error_t e) { logLine("INFO OTA error " + String(e)); });
    ArduinoOTA.begin();
}

// On the road there is no home WiFi: after 5 min without connection switch WiFi off
// (short drop-outs next to Bluetooth are normal), then retry for 60 s every 5 min.
static void wifiRetry() {
    static uint32_t lostSince = 0, offSince = 0;
    if (setupMode) return;
    if (WiFi.status() == WL_CONNECTED) { lostSince = 0; offSince = 0; return; }
    uint32_t now = millis();
    if (WiFi.getMode() == WIFI_OFF) {
        if (now - offSince < 300000) return;
        WiFi.mode(WIFI_STA);
        WiFi.setSleep(true);
        WiFi.begin(settings.wifiSsid, settings.wifiPass);
        lostSince = now - 240000;  // search window 60 s
        return;
    }
    if (!lostSince) lostSince = now;
    if (now - lostSince > 300000) { WiFi.mode(WIFI_OFF); offSince = now; }
}

void netLoop() {
    if (setupMode) dns.processNextRequest();
    ArduinoOTA.handle();
    wifiRetry();
}

bool netSetupMode() { return setupMode; }
bool netConnected() { return WiFi.status() == WL_CONNECTED; }
String netIp() { return setupMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString(); }

void netApplyTimezone() {
    setenv("TZ", settings.tz, 1);
    tzset();
}
