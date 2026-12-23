#include "keys.h"
#include "vehicle.h"
#include "log.h"

KeyStats keyStats;

// The 5 Hz key bit and the 10 Hz media command arrive slightly apart: a new press of the same key
// within 300 ms after its release is the same press.
void keysLoop() {
    static uint8_t last = 0;
    static uint32_t releasedAt[8];
    uint8_t k = vehKeysNow();
    for (int b = 3; b < 8; b++) {
        uint8_t m = 1 << b;
        if ((last & m) && !(k & m)) releasedAt[b] = millis();
        if (!(last & m) && (k & m) && releasedAt[b] && millis() - releasedAt[b] < 300) k &= ~m;
    }
    for (uint8_t i = 0; i < 5; i++) {
        uint8_t m = 0x80 >> i;
        if ((k & m) && !(last & m)) {
            keyStats.presses[i]++;
            keyStats.total++;
            keyStats.lastBit = m;
            keyStats.lastMs = millis();
            logLine(String("KEY ") + vehKeyName(m));
        }
    }
    last = k;
}
