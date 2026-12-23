#include "ice2.h"
#include "vehicle.h"

Vehicle veh;

static uint8_t checksum(const uint8_t* b, size_t n) {
    uint32_t s = 0;
    for (size_t i = 0; i < n; i++) s += b[i];
    return (uint8_t)(256 - (s & 0xFF));
}

size_t ice2Build(uint8_t start, uint16_t localId, const uint8_t* data, uint8_t len, uint8_t counter, uint8_t* out) {
    size_t p = ice2Begin(start, 1, out);
    p = ice2Add(out, p, localId, data, len);
    return ice2End(out, p, counter);
}

size_t ice2Begin(uint8_t start, uint8_t nLocals, uint8_t* out) {
    out[0] = start;
    out[1] = nLocals;
    return 2;
}

size_t ice2Add(uint8_t* out, size_t pos, uint16_t localId, const uint8_t* data, uint8_t len) {
    out[pos++] = localId >> 8;
    out[pos++] = localId & 0xFF;
    out[pos++] = len;
    memcpy(out + pos, data, len);
    return pos + len;
}

size_t ice2End(uint8_t* out, size_t pos, uint8_t counter) {
    out[pos++] = counter;
    out[pos] = checksum(out, pos);
    return pos + 1;
}

static uint32_t be(const uint8_t* p, int n) {
    uint32_t v = 0;
    while (n--) v = (v << 8) | *p++;
    return v;
}

static void copyText(char* dst, size_t cap, const uint8_t* d, uint8_t len) {
    size_t m = len < cap - 1 ? len : cap - 1;
    memcpy(dst, d, m);
    dst[m] = 0;
}

// Local 0x0001 of message 0x6B (ECU live data). d[0] is frame offset 5.
static void decodeEcu(const uint8_t* d, uint8_t n) {
    if (n < 33) return;
    uint16_t rpm = be(d, 2);
    if (rpm && !veh.rpm) veh.engineOnMs = millis();
    veh.rpm         = rpm;
    veh.speed       = d[2];
    veh.injMs       = d[3] * 0.5f;
    veh.ignDeg      = d[4] - 30;
    veh.iscPct      = d[5] * 0.5f;
    veh.battV       = d[6] * 18.75f / 256;
    veh.tpsV        = d[7] * 5.0f / 256;
    veh.throttlePct = d[8] * 125.0f / 256;
    veh.apsV        = d[9] * 5.0f / 256;
    veh.apsPct      = d[10] * 125.0f / 256;
    veh.o2V1        = d[11] * 5.0f / 256;
    veh.o2V2        = d[12] * 5.0f / 256;
    veh.tiltV       = d[13] * 5.0f / 256;
    veh.coolantC    = d[14] - 30;
    veh.intakeC     = d[15] - 30;
    veh.mapKpa      = d[16] * 127.0f / 256;
    veh.map2Kpa     = d[17] * 127.0f / 256;
    veh.baroKpa     = d[18] * 127.0f / 256;
    veh.gear        = d[19] - 128;
    veh.mode        = d[20] - 128;
    veh.sw          = d[21];
    veh.o2CtrlPct   = (d[22] - 50) * 100.0f / 256;
    veh.dtcCount    = d[23];
    veh.dtc         = be(d + 24, 2);
    veh.fuelSys     = d[26];
    veh.loadPct     = d[27] * 100.0f / 255;
    veh.secAir      = d[28];
    veh.trimS1      = d[29];
    veh.trimL1      = d[30];
    veh.trimS2      = d[31];
    veh.trimL2      = d[32];
    veh.tEcu        = millis();
}

int ice2Decode(const uint8_t* b, size_t n) {
    if (n < 4 || checksum(b, n - 1) != b[n - 1]) return -1;
    size_t i = 2;
    for (uint8_t k = 0; k < b[1] && i + 3 <= n - 2; k++) {
        uint16_t id = be(b + i, 2);
        uint8_t  len = b[i + 2];
        const uint8_t* d = b + i + 3;
        if (i + 3 + len > n - 2) return -1;
        switch (id) {
            case 0x0001: decodeEcu(d, len); break;
            case 0x0048: if (len == 4) veh.odo100m = be(d, 4); break;
            // media commands: the TFT translates handlebar keys into them (10 Hz, catches short presses)
            case 0x011D:
                if (len >= 1 && (d[0] == 0x05 || d[0] == 0x06)) { veh.cmdKeys = d[0] == 0x05 ? 0x80 : 0x40; veh.tCmd = millis(); }
                break;
            case 0x0117:
                if (len >= 1 && d[0] >= 1 && d[0] <= 3) {
                    static const uint8_t m[] = {0, 0x20, 0x10, 0x08};
                    veh.cmdKeys = m[d[0]];
                    veh.tCmd = millis();
                }
                break;
            case 0x02A3:
                if (len >= 1 && d[0] != 0xFE) { veh.keys = d[0] & 0xF8; veh.tSw = millis(); }  // 0x04 belongs to the TFT
                if (len >= 2 && d[1] != 0xFE) veh.tftMode = d[1];
                break;
            case 0xF190: copyText(veh.vin, sizeof(veh.vin), d, len); break;
            case 0xF194:
                for (uint8_t k2 = 0; k2 < len && k2 < 5; k2++) snprintf(veh.ecuSw + 2 * k2, 3, "%02X", d[k2]);
                veh.t6A = millis();
                break;
            case 0xF197: copyText(veh.ecuModel, sizeof(veh.ecuModel), d, len); break;
            case 0xF1A1: if (len == 4) veh.ecuOnS = be(d, 4); break;
            case 0xF1A2: if (len == 2) veh.ignCycles = be(d, 2); break;
            case 0xF421: if (len == 2) veh.kmSinceMil = be(d, 2); break;
            case 0xF44D: if (len == 2) veh.timeSinceMil = be(d, 2); break;
            case 0xF701: if (len == 4) veh.f701 = be(d, 4); break;
            case 0xF702: if (len == 4) veh.f702 = be(d, 4); break;
        }
        i += 3 + len;
    }
    return b[0];
}

uint8_t vehKeysNow() {
    uint8_t k = veh.keys;
    if (veh.tCmd && millis() - veh.tCmd < 300) k |= veh.cmdKeys;
    return k;
}

const char* vehKeyName(uint8_t bit) {
    switch (bit) {
        case 0x80: return "up";
        case 0x40: return "down";
        case 0x20: return "left";
        case 0x10: return "right";
        case 0x08: return "ok";
    }
    return "";
}
