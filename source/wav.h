#pragma once

#include <cstddef>
#include <cstdint>

struct WavInfo {
    int channels = 0;
    int rate = 0;
    int bits = 0;
    const uint8_t* pcm = nullptr;
    size_t pcmBytes = 0;
};

bool parseWav(const uint8_t* data, size_t size, WavInfo& out);