#pragma once

#include <cmath>
#include <cstddef>
#include <cstdio>

constexpr int TT_SIZE_COUNT = 5;
constexpr int TT_DURATION_COUNT = 4;
constexpr int TT_SIZES[TT_SIZE_COUNT] = {5, 6, 7, 8, 9};
constexpr int TT_SECONDS[TT_DURATION_COUNT] = {30, 60, 120, 240};

inline int ttRowId(int sizeIdx, int durIdx) { return sizeIdx * TT_DURATION_COUNT + durIdx; }
inline int ttSizeIdx(int rowId) { return rowId / TT_DURATION_COUNT; }
inline int ttDurIdx(int rowId) { return rowId % TT_DURATION_COUNT; }

inline void fmtClock(char* out, size_t n, float remainingMs) {
    const int s = (int)std::ceil((remainingMs > 0.f ? remainingMs : 0.f) / 1000.f);
    std::snprintf(out, n, "%d:%02d", s / 60, s % 60);
}

struct TrialClock {
    float remainingMs = 0.f;
    bool running = false;
    bool over = false;

    void reset(int seconds) {
        remainingMs = seconds * 1000.f;
        running = false;
        over = false;
    }
    void start() {
        if (!over) running = true;
    }
    void tick(float dtMs) {
        if (!running || over) return;
        remainingMs -= dtMs;
        if (remainingMs <= 0.f) {
            remainingMs = 0.f;
            over = true;
            running = false;
        }
    }
};
