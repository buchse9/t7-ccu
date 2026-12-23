// t7-ccu – read the data of a Yamaha Ténéré 700 through its CCU and show it on an M5Stack StickS3
// (display + web page). Setup (WiFi, pairing, settings) happens on the web page.
#include <Arduino.h>
#include <BLEDevice.h>
#include "t7ccu.h"
#include "settings.h"
#include "net.h"
#include "web.h"
#include "display.h"
#include "keys.h"
#include "log.h"
#include "version.h"

static void serialCommands() {  // tiny debug console on USB: raw on|off, status
    static String buf;
    while (Serial.available()) {
        char ch = Serial.read();
        if (ch != '\n') { if (ch != '\r' && buf.length() < 64) buf += ch; continue; }
        buf.trim();
        if (buf == "raw on" || buf == "raw off") ccuRaw(buf == "raw on");
        else if (buf == "status") logLine(ccuStatus());
        buf = "";
    }
}

void setup() {
    Serial.begin(115200);
    logBegin();
    displayBegin();
    settingsLoad();
    displayApply();

    // button A held for 3 s at power-on = setup hotspot (e.g. to change WiFi)
    uint32_t held = 0;
    while (displayButtonAHeld() && held < 3000) { delay(50); held += 50; }
    netBegin(held >= 3000);
    webBegin();
    logLine(String("BOOT t7-ccu ") + FW_VERSION + " reset=" + logResetReason() + " ip=" + netIp());

    if (netSetupMode()) return;  // no Bluetooth while the setup hotspot runs (shared radio)
    BLEDevice::init("t7-ccu");
    ccuSetLogger(logLine);
    ccuEnable(settings.ccuEnabled);
    ccuPhoneEmulation(settings.phoneEmulation);
    ccuBegin(CcuConfig(settings.ccuAddr, settings.ccuId, settings.ccuPass));
}

void loop() {
    netLoop();
    webLoop();
    serialCommands();
    if (!netSetupMode()) {
        ccuLoop();
        keysLoop();
    }
    if (displayLoop() == UI_MARK) {
        logLine("MARK");
        displayMessage(settingsDe() ? "Markierung im Log" : "Mark set in the log");
    }
    delay(2);
}
