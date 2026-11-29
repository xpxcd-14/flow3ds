// this generates puzzles in-game (no 3ds dependencies)
#pragma once

#include <cstdint>

#include "board.h"

struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed) : s(seed ? seed : 0x9E3779B97F4A7C15ull) {
        for (int i = 0; i < 4; ++i) next();
    }
    uint32_t next() {
        s ^= s >> 12;
        s ^= s << 25;
        s ^= s >> 27;
        return (uint32_t)((s * 0x2545F4914F6CDD1Dull) >> 32);
    }
    int range(int n) { return (int)(next() % (uint32_t)n); }  // 0..n-1
};

bool generateLevel(int size, uint64_t seed, LevelDef& out);

// date as a YYYYMMDD number, based on seconds since 1970 (console's local time).
int ymdFromEpoch(long long epochSeconds);

constexpr int DAILY_MIN = 2, DAILY_MAX = 12;
int dailyCount(int ymd);
int dailySize(int ymd, int idx);
LevelDef dailyLevel(int ymd, int idx);

constexpr int WEEKLY_COUNT = 30;
int dayNumber(int ymd);            
int ymdFromDayNumber(int days);
int weekStart(int ymd);            
int weeklySize(int week, int idx);
LevelDef weeklyLevel(int week, int idx);

struct Rgb8 { uint8_t r, g, b; };
Rgb8 dailyColor(int ymd, int idx);
