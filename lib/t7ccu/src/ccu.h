#pragma once
// t7ccu – connection to the Yamaha CCU (Communication Control Unit) of the Ténéré 700 over BLE.
// Logs in like the Y-Connect app, keeps the link alive with the heartbeat and decodes all data
// into `veh` (vehicle.h). Runs in its own FreeRTOS task; call ccuLoop() from loop().
//
//   BLEDevice::init("my-device");
//   ccuSetLogger([](const String& s) { Serial.println(s); });
//   ccuBegin({"aa:bb:cc:dd:ee:ff", "<14-char CCU id>", "<6-digit passkey>"});
//   // first time only, ignition on: ccuPairWindow(120);
//   loop() { ccuLoop(); … veh.rpm … }
#include <Arduino.h>

struct CcuConfig {
    char addr[18] = "";    // BLE address of the CCU (device "YCCU_…"), empty = not set up yet (discovery only)
    char id[15] = "";      // 14 characters from the name YCCU_<id>
    char passkey[7] = "";  // 6-digit passkey (only needed for the first pairing)
    CcuConfig() = default;
    CcuConfig(const char* a, const char* i, const char* p);
};

struct CcuDevice {        // a CCU seen while scanning
    char     name[24];
    char     addr[18];
    int      rssi;
    uint32_t seenMs;
};

struct CcuStats {
    uint32_t frames, bad, dropped, logins, scans, scanDevices, seen;
};

enum CcuPairState : uint8_t { PAIR_IDLE, PAIR_OPEN, PAIR_DONE, PAIR_TIMEOUT };

typedef void (*CcuLogFn)(const String& line);

void ccuSetLogger(CcuLogFn fn);         // "CCU …" lines and raw frames "FRM …" (default: Serial)
void ccuBegin(const CcuConfig& cfg);    // after BLEDevice::init(); sets up BLE security and starts the task
void ccuSetConfig(const CcuConfig& cfg);  // change at runtime (reconnects)
CcuConfig ccuConfig();
void ccuLoop();                         // from loop(): forwards log lines

void ccuEnable(bool on);                // off = leave the CCU to the Y-Connect app
bool ccuEnabled();
void ccuPhoneEmulation(bool on);        // send media/navi data like Y-Connect; unlocks the TFT music screen (keys)
bool ccuPhoneEmulationOn();
void ccuRaw(bool on);                   // log every frame as hex

// Pairing: the CCU asks for a Just-Works bond on first contact. It is only accepted while the window
// is open; the window closes itself after a successful pairing or after `seconds`.
void         ccuPairWindow(uint16_t seconds);
CcuPairState ccuPairState();
uint16_t     ccuPairSecondsLeft();
bool         ccuForget();               // remove the bond with the configured CCU

bool ccuConnected();
bool ccuLoggedIn();
bool ccuBusy();                         // seen / connecting / connected
int  ccuDevices(CcuDevice* out, int max);  // CCUs seen in the last 60 s (name starts with YCCU_)
CcuStats ccuStats();
String   ccuStatus();                   // one-line summary for logs

// Crash diagnostics: last step of the connection sequence (survives a panic reset)
uint32_t ccuDiagStep();
