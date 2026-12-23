#pragma once
// Decoded vehicle data of the Yamaha Ténéré 700 (DM20), filled by the ICE2 decoder (ice2.cpp).
// Field offsets and scaling: docs/en/protocol.md.
#include <Arduino.h>

struct Vehicle {
    // --- live data, message 0x6B local 0x0001 (~10 Hz) ---
    uint32_t tEcu = 0;        // millis() of the last 0x6B frame
    uint16_t rpm = 0;
    uint8_t  speed = 0;       // km/h
    float    injMs = 0;       // injection time
    int      ignDeg = 0;      // ignition timing
    float    iscPct = 0;      // idle speed control valve
    float    battV = 0;       // 0 while the engine is off
    float    tpsV = 0, throttlePct = 0;  // throttle valve sensor voltage / relative opening
    float    apsV = 0, apsPct = 0;       // grip (accelerator position) sensor voltage / relative
    float    o2V1 = 0, o2V2 = 0;         // lambda sensor bank 1/2
    float    tiltV = 0;                  // tilt / oil pressure sensor
    int      coolantC = 0, intakeC = 0;
    float    mapKpa = 0, map2Kpa = 0, baroKpa = 0;
    int      gear = 0;        // 0 = neutral
    int      mode = 0;        // riding mode
    uint8_t  sw = 0;          // switch bits (brake is not reported by the T700)
    float    o2CtrlPct = 0;   // lambda control
    uint8_t  dtcCount = 0;
    uint16_t dtc = 0;         // fault code (FI)
    uint8_t  fuelSys = 0, secAir = 0;
    float    loadPct = 0;
    uint8_t  trimS1 = 128, trimL1 = 128, trimS2 = 128, trimL2 = 128;  // fuel trims, 128 = 0 %
    uint32_t odo100m = 0;     // odometer of the ECU, 0.1 km (local 0x0048)
    uint32_t engineOnMs = 0;  // millis() when rpm went above 0

    // --- handlebar keys, message 0x6C local 0x02A3 (~5 Hz) + key commands in 0x6B (~10 Hz) ---
    uint32_t tSw = 0;         // millis() of the last 0x02A3
    uint8_t  keys = 0;        // key bits, only while the TFT shows the music screen
    uint8_t  tftMode = 0;     // byte 1 of 0x02A3: 0x18 = music screen active
    uint8_t  cmdKeys = 0;     // key bits derived from the media commands (0x011D / 0x0117)
    uint32_t tCmd = 0;

    // --- once per login, message 0x6A ---
    uint32_t t6A = 0;
    char     vin[18] = "";
    char     ecuSw[12] = "";      // F194 (hex)
    char     ecuModel[8] = "";    // F197
    uint32_t ecuOnS = 0;          // F1A1 ECU operating time in seconds
    uint16_t ignCycles = 0;       // F1A2 ignition cycles
    uint16_t kmSinceMil = 0;      // F421
    uint16_t timeSinceMil = 0;    // F44D
    uint32_t f701 = 0, f702 = 0;  // ×0.01, meaning unclear (observed 23.65 once, 0 otherwise)

    bool fresh(uint32_t maxAgeMs = 2000) const { return tEcu && millis() - tEcu < maxAgeMs; }
};

extern Vehicle veh;

// Handlebar keys as bits: 0x80 up, 0x40 down, 0x20 left, 0x10 right, 0x08 OK.
// Combines the 5 Hz key bits with the 10 Hz media commands, so short presses are not missed.
uint8_t     vehKeysNow();
const char* vehKeyName(uint8_t bit);  // "up", "down", "left", "right", "ok"
