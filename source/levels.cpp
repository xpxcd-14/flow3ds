#include "levels.h"

#include <dirent.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdlib>

static bool parseSolution(const char* s, const LevelDef& d, std::vector<std::vector<Point>>& out) {
    out.clear();
    std::vector<Point> cur;
    const char* p = s;
    auto flush = [&]() {
        if (!cur.empty()) out.push_back(cur);
        cur.clear();
    };
    while (*p) {
        if (*p == '|') { flush(); ++p; continue; }
        if (*p == ';' || *p == ' ' || *p == '\r' || *p == '\n') { ++p; continue; }
        char* end = nullptr;
        const long x = strtol(p, &end, 10);
        if (end == p || *end != ',') return false;
        p = end + 1;
        const long y = strtol(p, &end, 10);
        if (end == p) return false;
        p = end;
        cur.push_back({(int)x, (int)y});
    }
    flush();
    if (out.size() != d.flows.size()) return false;
    for (size_t i = 0; i < out.size(); ++i) {
        const auto& path = out[i];
        if (path.size() < 2) return false;
        const FlowDef& f = d.flows[i];
        const bool fwd = path.front() == f.a && path.back() == f.b;
        const bool bwd = path.front() == f.b && path.back() == f.a;
        if (!fwd && !bwd) return false;
        for (size_t k = 0; k < path.size(); ++k) {
            if (path[k].x < 0 || path[k].y < 0 || path[k].x >= d.w || path[k].y >= d.h) return false;
            if (k > 0 && std::abs(path[k].x - path[k - 1].x) + std::abs(path[k].y - path[k - 1].y) != 1) return false;
        }
    }
    return true;
}

bool parseLevelLine(const char* line, LevelDef& out) {
    std::vector<int> v;
    const char* p = line;
    while (*p && *p != '#') {
        char* end = nullptr;
        const long n = strtol(p, &end, 10);
        if (end == p) {
            if (*p == ',' || *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') { ++p; continue; }
            return false;
        }
        v.push_back((int)n);
        p = end;
    }
    if (v.size() < 6 || (v.size() - 2) % 4 != 0) return false;

    LevelDef d;
    d.w = v[0];
    d.h = v[1];
    if (d.w < 2 || d.h < 2 || d.w > 20 || d.h > 20) return false;
    const size_t nFlows = (v.size() - 2) / 4;
    if (nFlows > 16) return false;

    std::vector<bool> used((size_t)d.w * d.h, false);
    for (size_t i = 0; i < nFlows; ++i) {
        FlowDef f;
        f.a = {v[2 + i * 4], v[3 + i * 4]};
        f.b = {v[4 + i * 4], v[5 + i * 4]};
        for (const Point& q : {f.a, f.b}) {
            if (q.x < 0 || q.y < 0 || q.x >= d.w || q.y >= d.h) return false;
            if (used[(size_t)q.y * d.w + q.x]) return false;
            used[(size_t)q.y * d.w + q.x] = true;
        }
        d.flows.push_back(f);
    }
    if (*p == '#') {
        std::vector<std::vector<Point>> sol;
        if (parseSolution(p + 1, d, sol)) d.solution = sol;
    }
    out = d;
    return true;
}

static bool loadPackFile(const std::string& path, const std::string& fileName, Pack& pack) {
    FILE* f = fopen(path.c_str(), "r");
    if (!f) return false;
    pack.file = fileName;
    pack.name = fileName;
    char buf[8192];
    while (fgets(buf, sizeof buf, f)) {
        char* s = buf;
        while (*s == ' ' || *s == '\t') ++s;
        if (*s == '\0' || *s == '\n' || *s == '\r' || *s == '#') continue;
        if (strncmp(s, "@name", 5) == 0) {
            s += 5;
            while (*s == ' ' || *s == '\t') ++s;
            size_t len = strlen(s);
            while (len && (s[len - 1] == '\n' || s[len - 1] == '\r')) s[--len] = '\0';
            if (len) pack.name = s;
            continue;
        }
        if (strncmp(s, "@group", 6) == 0) {
            s += 6;
            while (*s == ' ' || *s == '\t') ++s;
            size_t len = strlen(s);
            while (len && (s[len - 1] == '\n' || s[len - 1] == '\r')) s[--len] = '\0';
            pack.group = s;
            continue;
        }
        if (strncmp(s, "@color", 6) == 0) {
            int r, g, b;
            if (sscanf(s + 6, "%d , %d , %d", &r, &g, &b) == 3 || sscanf(s + 6, "%d %d %d", &r, &g, &b) == 3) {
                pack.r = r < 0 ? 0 : r > 255 ? 255 : r;
                pack.g = g < 0 ? 0 : g > 255 ? 255 : g;
                pack.b = b < 0 ? 0 : b > 255 ? 255 : b;
            }
            continue;
        }
        LevelDef d;
        if (parseLevelLine(s, d)) pack.levels.push_back(d);
    }
    fclose(f);
    return !pack.levels.empty();
}

bool loadPacks(const char* dir, std::vector<Pack>& out) {
    DIR* dp = opendir(dir);
    if (!dp) return false;
    std::vector<std::string> names;
    while (dirent* e = readdir(dp)) {
        const std::string n = e->d_name;
        if (n.size() > 4 && n.compare(n.size() - 4, 4, ".txt") == 0) names.push_back(n);
    }
    closedir(dp);
    std::sort(names.begin(), names.end());
    for (const auto& n : names) {
        Pack p;
        if (loadPackFile(std::string(dir) + "/" + n, n, p)) out.push_back(std::move(p));
    }
    return !out.empty();
}
