#pragma once
// WiFi: home network (station) or setup hotspot "t7-ccu-setup", mDNS "t7-ccu.local", OTA updates.
#include <Arduino.h>

extern const char* HOSTNAME;
extern volatile uint32_t netTraffic;  // counts web/OTA activity (traffic dot)

void netBegin(bool forceSetup);  // forceSetup: open the hotspot even if WiFi is configured
void netLoop();
void netApplyTimezone();         // after settings.tz changed
bool netSetupMode();             // hotspot active
bool netConnected();
String netIp();
