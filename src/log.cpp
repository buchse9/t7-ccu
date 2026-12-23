#include "log.h"
#include "ccu.h"

static const int N = 40, L = 72;
RTC_NOINIT_ATTR static char     ring[N][L];
RTC_NOINIT_ATTR static uint32_t head, magic, boots;

void logBegin() {
    if (magic != 0x7CC0AB01 || esp_reset_reason() == ESP_RST_POWERON) {
        memset(ring, 0, sizeof(ring));
        head = 0;
        boots = 0;
        magic = 0x7CC0AB01;
    }
    boots++;
}

void logLine(const String& s) {
    Serial.println(s);
    if (s.startsWith("FRM")) return;  // raw frames only on Serial
    snprintf(ring[head % N], L, "#%lu %lus %s", (unsigned long)boots, (unsigned long)(millis() / 1000), s.c_str());
    head++;
}

String logJson() {
    String j = "[";
    uint32_t n = head < (uint32_t)N ? head : N;
    for (uint32_t i = head - n; i < head; i++) {
        if (i != head - n) j += ",";
        j += "\"";
        for (const char* c = ring[i % N]; *c; c++) {
            if (*c == '"' || *c == '\\') j += '\\';
            j += ((uint8_t)*c < 0x20) ? ' ' : *c;
        }
        j += "\"";
    }
    return j + "]";
}

String logResetReason() {
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON: return "power-on";
        case ESP_RST_SW: return "software";
        case ESP_RST_PANIC: return "panic (step " + String(ccuDiagStep()) + ")";
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT: return "watchdog (step " + String(ccuDiagStep()) + ")";
        case ESP_RST_BROWNOUT: return "brownout";
        default: return String((int)esp_reset_reason());
    }
}
