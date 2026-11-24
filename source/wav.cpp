#include "wav.h"

#include <cstring>

static uint32_t rd32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }
static uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }

bool parseWav(const uint8_t* d, size_t n, WavInfo& out) {
    if (n < 12 || memcmp(d, "RIFF", 4) != 0 || memcmp(d + 8, "WAVE", 4) != 0) return false;
    WavInfo info;
    bool haveFmt = false, haveData = false;
    size_t pos = 12;
    while (pos + 8 <= n) {
        const uint32_t sz = rd32(d + pos + 4);
        const uint8_t* body = d + pos + 8;
        const size_t avail = n - (pos + 8);
        if (memcmp(d + pos, "fmt ", 4) == 0 && sz >= 16 && avail >= 16) {
            const uint16_t tag = rd16(body);
            if (tag != 1 && tag != 0xFFFE) return false;
            info.channels = rd16(body + 2);
            info.rate = (int)rd32(body + 4);
            info.bits = rd16(body + 14);
            haveFmt = true;
        } else if (memcmp(d + pos, "data", 4) == 0) {
            info.pcm = body;
            info.pcmBytes = sz < avail ? sz : avail;
            haveData = true;
        }
        pos += 8 + (size_t)sz + (sz & 1);
    }
    if (!haveFmt || !haveData) return false;
    if (info.bits != 16 || (info.channels != 1 && info.channels != 2) || info.rate <= 0) return false;
    out = info;
    return true;
}
