#pragma once
// Persistent settings (NVS namespace "t7ccu"). Nothing secret is compiled into the firmware:
// WiFi, CCU and device password are set up through the setup hotspot and the web page.
#include <Arduino.h>

struct Settings {
    char     lang[3] = "de";          // "de" or "en" (display + default for the web page)
    char     devPass[17] = "";        // device password: setup hotspot, web settings, OTA (generated on first boot)
    char     wifiSsid[33] = "";
    char     wifiPass[65] = "";
    char     ccuAddr[18] = "";
    char     ccuId[15] = "";
    char     ccuPass[7] = "";
    char     tz[48] = "CET-1CEST,M3.5.0,M10.5.0/3";  // POSIX time zone; local time is sent to the TFT
    bool     ccuEnabled = true;
    bool     phoneEmulation = true;   // needed for the TFT music screen (handlebar keys)
    uint8_t  rotation = 0;            // 0 or 2
    uint8_t  brightness = 90;
    uint16_t displayOffS = 60;        // 0 = never
    uint8_t  page = 0;
};

extern Settings settings;

void settingsLoad();   // also generates the device password on first boot
void settingsSave();
bool settingsDe();     // German UI?
