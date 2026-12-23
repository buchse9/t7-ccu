#pragma once
// Handlebar key statistics (order: up, down, left, right, ok = bits 0x80 … 0x08)
#include <Arduino.h>

struct KeyStats {
    uint32_t presses[5] = {0, 0, 0, 0, 0};
    uint32_t total = 0;
    uint8_t  lastBit = 0;
    uint32_t lastMs = 0;
};

extern KeyStats keyStats;
void keysLoop();   // from loop(): count presses, log "KEY …"
