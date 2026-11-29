#include "gen.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <cstdlib>
#include <vector>

namespace {

constexpr int MIN_SEG = 3;  // minimum length of each segment (in squares)

constexpr double TURN_TEMP = 0.9;

int countTurns(const std::vector<Point>& p) {
    int t = 0;
    for (size_t i = 2; i < p.size(); ++i)
        if (p[i].x - p[i - 1].x != p[i - 1].x - p[i - 2].x || p[i].y - p[i - 1].y != p[i - 1].y - p[i - 2].y) ++t;
    return t;
}

bool tooWinding(const std::vector<std::vector<Point>>& segs, int n) {
    int tot = 0, cnt = 0;
    for (const auto& s : segs) {
        const int t = countTurns(s), len = (int)s.size();
        tot += t;
        cnt += std::max(len - 2, 0);
        if (len >= 8 && t > 0.55 * (len - 2)) return true;
    }
    return tot > (0.18 + 1.5 / n) * std::max(cnt, 1);
}

std::vector<Point> hamiltonianPath(int n, Rng& rng) {
    std::vector<Point> path;
    path.reserve((size_t)n * n);
    for (int y = 0; y < n; ++y) {
        if (y % 2 == 0)
            for (int x = 0; x < n; ++x) path.push_back({x, y});
        else
            for (int x = n - 1; x >= 0; --x) path.push_back({x, y});
    }
    const int iters = 25 * n * n;
    int cur = countTurns(path);
    for (int it = 0; it < iters; ++it) {
        if (rng.range(2) == 0) std::reverse(path.begin(), path.end());
        const Point head = path.back();
        Point nb[4];
        int cnt = 0;
        static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
        for (int k = 0; k < 4; ++k) {
            const int x = head.x + dx[k], y = head.y + dy[k];
            if (x >= 0 && y >= 0 && x < n && y < n) nb[cnt++] = {x, y};
        }
        const Point q = nb[rng.range(cnt)];
        int j = 0;
        while (!(path[(size_t)j] == q)) ++j;
        if (j >= (int)path.size() - 2) continue;
        std::reverse(path.begin() + j + 1, path.end());
        const int t = countTurns(path);
        if (t > cur && (double)rng.next() / 4294967296.0 >= std::exp(-(t - cur) / TURN_TEMP))
            std::reverse(path.begin() + j + 1, path.end());  // undo
        else
            cur = t;
    }
    return path;
}

std::vector<std::vector<Point>> cutPath(const std::vector<Point>& path, int k, Rng& rng) {
    const int total = (int)path.size();
    const int remaining = total - k * MIN_SEG;
    const int m = remaining + k - 1;
    std::vector<int> bars((size_t)m);
    for (int i = 0; i < m; ++i) bars[(size_t)i] = i;
    for (int i = 0; i < k - 1; ++i) {  
        const int j = i + rng.range(m - i);
        std::swap(bars[(size_t)i], bars[(size_t)j]);
    }
    std::sort(bars.begin(), bars.begin() + (k - 1));
    std::vector<int> lens;
    int prev = -1;
    for (int i = 0; i < k - 1; ++i) {
        lens.push_back(MIN_SEG + (bars[(size_t)i] - prev - 1));
        prev = bars[(size_t)i];
    }
    lens.push_back(MIN_SEG + (m - prev - 1));
    std::vector<std::vector<Point>> segs;
    size_t pos = 0;
    for (int len : lens) {
        segs.emplace_back(path.begin() + (long)pos, path.begin() + (long)pos + len);
        pos += (size_t)len;
    }
    return segs;
}

}  // namespace

bool generateLevel(int size, uint64_t seed, LevelDef& out) {
    if (size < 3 || size > 14) return false;
    Rng rng(seed * 0x9E3779B97F4A7C15ull + (uint64_t)size);
    for (int attempt = 0; attempt < 500; ++attempt) {
        const int k = size == 9 ? size - 1 + rng.range(3) : size - 1 + rng.range(2);
        if (size * size - k * MIN_SEG < 0) continue;
        auto segs = cutPath(hamiltonianPath(size, rng), k, rng);
        bool bad = false;  
        for (const auto& s : segs)
            if (std::abs(s.front().x - s.back().x) + std::abs(s.front().y - s.back().y) == 1) bad = true;
        if (bad) continue;
        if (tooWinding(segs, size)) continue;
        for (int i = (int)segs.size() - 1; i > 0; --i) std::swap(segs[(size_t)i], segs[(size_t)rng.range(i + 1)]);
        LevelDef d;
        d.w = d.h = size;
        for (const auto& s : segs) d.flows.push_back({s.front(), s.back()});
        d.solution = segs;
        out = d;
        return true;
    }
    return false;
}

int ymdFromEpoch(long long epochSeconds) {
    const time_t t = (time_t)epochSeconds;
    struct tm tmv;
    gmtime_r(&t, &tmv);
    return (tmv.tm_year + 1900) * 10000 + (tmv.tm_mon + 1) * 100 + tmv.tm_mday;
}

namespace {
uint64_t dailySeed(int ymd, int idx) { return (uint64_t)ymd * 1000003ull + (uint64_t)idx * 7919ull + 12345ull; }
}  // namespace

int dailyCount(int ymd) {
    Rng r(dailySeed(ymd, 99) ^ 0x3C3C3C3Cull);
    return DAILY_MIN + r.range(DAILY_MAX - DAILY_MIN + 1);
}

int dailySize(int ymd, int idx) {
    Rng r(dailySeed(ymd, idx) ^ 0xA5A5A5A5ull);
    return 5 + r.range(4);  // 5, 6, 7 or 8
}

LevelDef dailyLevel(int ymd, int idx) {
    LevelDef d;
    generateLevel(dailySize(ymd, idx), dailySeed(ymd, idx), d);
    return d;
}

Rgb8 dailyColor(int ymd, int idx) {
    // random color for daily levels buttons
    Rng base(dailySeed(ymd, 0) ^ 0x5151ull);
    Rng jitter(dailySeed(ymd, idx) ^ 0x7777ull);
    const float hue = (float)(((base.range(360) + idx * (360 / dailyCount(ymd)) + jitter.range(13) - 6) % 360 + 360) % 360);
    const float s = 0.75f, v = (idx % 2 == 0) ? 0.82f : 0.62f;  // alt brightness
    const float hp = hue / 60.f;
    const float cch = v * s, x = cch * (1.f - std::fabs(std::fmod(hp, 2.f) - 1.f)), m = v - cch;
    float r = 0, g = 0, b = 0;
    switch ((int)hp) {
        case 0: r = cch; g = x; break;
        case 1: r = x; g = cch; break;
        case 2: g = cch; b = x; break;
        case 3: g = x; b = cch; break;
        case 4: r = x; b = cch; break;
        default: r = cch; b = x; break;
    }
    return {(uint8_t)((r + m) * 255.f), (uint8_t)((g + m) * 255.f), (uint8_t)((b + m) * 255.f)};
}
