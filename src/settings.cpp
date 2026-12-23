#include "settings.h"
#include <Preferences.h>
#include <esp_random.h>

Settings settings;

static void getStr(Preferences& p, const char* key, char* dst, size_t cap) {
    String v = p.getString(key, dst);
    strlcpy(dst, v.c_str(), cap);
}

void settingsLoad() {
    Preferences p;
    p.begin("t7ccu", true);
    getStr(p, "lang", settings.lang, sizeof(settings.lang));
    getStr(p, "devpass", settings.devPass, sizeof(settings.devPass));
    getStr(p, "ssid", settings.wifiSsid, sizeof(settings.wifiSsid));
    getStr(p, "wpass", settings.wifiPass, sizeof(settings.wifiPass));
    getStr(p, "ccuaddr", settings.ccuAddr, sizeof(settings.ccuAddr));
    getStr(p, "ccuid", settings.ccuId, sizeof(settings.ccuId));
    getStr(p, "ccupass", settings.ccuPass, sizeof(settings.ccuPass));
    getStr(p, "tz", settings.tz, sizeof(settings.tz));
    settings.ccuEnabled = p.getBool("ccuon", true);
    settings.phoneEmulation = p.getBool("phone", true);
    settings.rotation = p.getUChar("rot", 0);
    settings.brightness = p.getUChar("bright", 90);
    settings.displayOffS = p.getUShort("dispoff", 60);
    settings.page = p.getUChar("page", 0);
    p.end();

    bool dirty = false;
    if (!settings.devPass[0]) {
        // 10 characters without look-alikes (0/O, 1/l/I)
        static const char A[] = "abcdefghijkmnpqrstuvwxyz23456789";
        for (int i = 0; i < 10; i++) settings.devPass[i] = A[esp_random() % (sizeof(A) - 1)];
        settings.devPass[10] = 0;
        dirty = true;
    }
    if (dirty) settingsSave();
}

void settingsSave() {
    Preferences p;
    p.begin("t7ccu", false);
    p.putString("lang", settings.lang);
    p.putString("devpass", settings.devPass);
    p.putString("ssid", settings.wifiSsid);
    p.putString("wpass", settings.wifiPass);
    p.putString("ccuaddr", settings.ccuAddr);
    p.putString("ccuid", settings.ccuId);
    p.putString("ccupass", settings.ccuPass);
    p.putString("tz", settings.tz);
    p.putBool("ccuon", settings.ccuEnabled);
    p.putBool("phone", settings.phoneEmulation);
    p.putUChar("rot", settings.rotation);
    p.putUChar("bright", settings.brightness);
    p.putUShort("dispoff", settings.displayOffS);
    p.putUChar("page", settings.page);
    p.end();
}

bool settingsDe() { return settings.lang[0] != 'e'; }
