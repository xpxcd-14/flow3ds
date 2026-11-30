#include "save.h"
#include "gen.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>

namespace {
void addf(std::string& out, const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    out += buf;
}
}  // namespace

void SaveData::load(const char* path) {
    data_.clear();
    hintsUsed_ = 0;
    bonusHints_ = 0;
    dailyDate_ = 0;
    dailyMask_ = 0;
    streakLast_ = streak_ = streakBest_ = daysPlayed_ = 0;
    weeklyWeek_ = 0; weeklyMask_ = 0;
    wStreakLast_ = wStreak_ = wStreakBest_ = weeksPlayed_ = 0;
    tt_.clear();
    FILE* f = fopen(path, "r");
    if (!f) return;

    char header[64] = {0};
    if (!fgets(header, sizeof header, f)) { fclose(f); return; }
    const bool v2 = strncmp(header, "FFSAVE 2", 8) == 0;
    if (!v2) rewind(f);

    char pack[128];
    int level;
    if (v2) {
        int completed, perfect;
        unsigned moves, ms;
        while (fscanf(f, "%127s", pack) == 1) {
            if (strcmp(pack, "@hints") == 0) {
                unsigned n = 0;
                if (fscanf(f, "%u", &n) == 1) hintsUsed_ = n;
                continue;
            }
            if (strcmp(pack, "@bonus") == 0) {
                unsigned n = 0;
                if (fscanf(f, "%u", &n) == 1) bonusHints_ = n;
                continue;
            }
            if (strcmp(pack, "@daily") == 0) {
                int d = 0, m = 0;
                if (fscanf(f, "%d %d", &d, &m) == 2) { dailyDate_ = d; dailyMask_ = m & ((1 << DAILY_MAX) - 1); }
                continue;
            }
            if (strcmp(pack, "@weekly") == 0) {
                int w = 0;
                unsigned m = 0;
                if (fscanf(f, "%d %u", &w, &m) == 2) { weeklyWeek_ = w; weeklyMask_ = m & ((1u << WEEKLY_COUNT) - 1); }
                continue;
            }
            if (strcmp(pack, "@wstreak") == 0) {
                int a = 0, b = 0, c = 0, d = 0;
                if (fscanf(f, "%d %d %d %d", &a, &b, &c, &d) == 4) { wStreakLast_ = a; wStreak_ = b; wStreakBest_ = c; weeksPlayed_ = d; }
                continue;
            }
            if (strcmp(pack, "@streak") == 0) {
                int a = 0, b = 0, c = 0, d = 0;
                if (fscanf(f, "%d %d %d %d", &a, &b, &c, &d) == 4) { streakLast_ = a; streak_ = b; streakBest_ = c; daysPlayed_ = d; }
                continue;
            }
            if (strcmp(pack, "@tt") == 0) {
                int sz = 0, secs = 0, best = 0;
                if (fscanf(f, "%d %d %d", &sz, &secs, &best) == 3 && best > 0) tt_[sz * 10000 + secs] = best;
                continue;
            }
            if (fscanf(f, "%d %d %d %u %u", &level, &completed, &perfect, &moves, &ms) != 5) break;
            if (level < 0 || level > 9999) continue;
            auto& v = data_[pack];
            if ((int)v.size() <= level) v.resize(level + 1);
            v[level].completed = completed != 0;
            v[level].perfect = perfect != 0;
            v[level].bestMoves = moves;
            v[level].bestMs = ms;
        }
    } else {
        int stars;
        unsigned ms;
        while (fscanf(f, "%127s %d %d %u", pack, &level, &stars, &ms) == 4) {
            if (level < 0 || level > 9999 || stars <= 0) continue;
            auto& v = data_[pack];
            if ((int)v.size() <= level) v.resize(level + 1);
            v[level].completed = true;
            v[level].bestMs = ms;
        }
    }
    fclose(f);
}

bool SaveData::save(const char* path) const {
    std::string out;
    out.reserve(64 * 1024);
    addf(out, "FFSAVE 2\n@hints %u\n@bonus %u\n@daily %d %d\n", (unsigned)hintsUsed_, (unsigned)bonusHints_, dailyDate_, dailyMask_);
    addf(out, "@streak %d %d %d %d\n", streakLast_, streak_, streakBest_, daysPlayed_);
    addf(out, "@weekly %d %u\n@wstreak %d %d %d %d\n", weeklyWeek_, weeklyMask_, wStreakLast_, wStreak_, wStreakBest_, weeksPlayed_);
    for (const auto& kv : tt_) addf(out, "@tt %d %d %d\n", kv.first / 10000, kv.first % 10000, kv.second);
    for (const auto& kv : data_)
        for (size_t i = 0; i < kv.second.size(); ++i) {
            const LevelRecord& r = kv.second[i];
            if (!r.completed) continue;
            addf(out, "%s %d %d %d %u %u\n", kv.first.c_str(), (int)i, 1, r.perfect ? 1 : 0, (unsigned)r.bestMoves, (unsigned)r.bestMs);
        }
    FILE* f = fopen(path, "w");
    if (!f) return false;
    const bool ok = fwrite(out.data(), 1, out.size(), f) == out.size();
    fclose(f);
    return ok;
}

LevelRecord SaveData::get(const std::string& pack, int level) const {
    auto it = data_.find(pack);
    if (it == data_.end() || level < 0 || level >= (int)it->second.size()) return LevelRecord();
    return it->second[level];
}

void SaveData::update(const std::string& pack, int level, bool perfect, uint32_t moves, uint32_t ms) {
    auto& v = data_[pack];
    if ((int)v.size() <= level) v.resize(level + 1);
    LevelRecord& r = v[level];
    r.completed = true;
    if (perfect) r.perfect = true; 
    if (r.bestMoves == 0 || moves < r.bestMoves) r.bestMoves = moves;
    if (r.bestMs == 0 || ms < r.bestMs) r.bestMs = ms;
}

int SaveData::completed(const std::string& pack) const {
    auto it = data_.find(pack);
    if (it == data_.end()) return 0;
    int n = 0;
    for (const auto& r : it->second) n += r.completed ? 1 : 0;
    return n;
}

int SaveData::stars(const std::string& pack) const {
    auto it = data_.find(pack);
    if (it == data_.end()) return 0;
    int n = 0;
    for (const auto& r : it->second) n += r.perfect ? 1 : 0;
    return n;
}

int SaveData::hintsAvailable(int starsTotal) const {
    const int n = starsTotal / 12 + (int)bonusHints_ - (int)hintsUsed_;
    return n > 0 ? n : 0;
}

void SaveData::dailySync(int ymd) {
    if (dailyDate_ != ymd) {
        dailyDate_ = ymd;
        dailyMask_ = 0;
    }
}

bool SaveData::dailyDone(int ymd, int idx) const {
    return dailyDate_ == ymd && idx >= 0 && idx < DAILY_MAX && (dailyMask_ & (1 << idx)) != 0;
}

int SaveData::dailyRemaining(int ymd) const {
    int n = 0;
    for (int i = 0; i < dailyCount(ymd); ++i) n += dailyDone(ymd, i) ? 0 : 1;
    return n;
}

bool SaveData::dailyComplete(int ymd, int idx) {
    dailySync(ymd);
    if (idx < 0 || idx >= dailyCount(ymd) || (dailyMask_ & (1 << idx))) return false;
    dailyMask_ |= 1 << idx;
    if (dailyMask_ == (1 << dailyCount(ymd)) - 1) {
        ++bonusHints_;
        const int diff = dayNumber(ymd) - dayNumber(streakLast_);
        streak_ = (streakLast_ != 0 && diff == 1) ? streak_ + 1 : 1;
        streakLast_ = ymd;
        if (streak_ > streakBest_) streakBest_ = streak_;
        ++daysPlayed_;
        return true;
    }
    return false;
}

bool SaveData::weeklyDone(int week, int idx) const {
    return weeklyWeek_ == week && idx >= 0 && idx < WEEKLY_COUNT && (weeklyMask_ & (1u << idx)) != 0;
}

int SaveData::weeklyRemaining(int week) const {
    int n = 0;
    for (int i = 0; i < WEEKLY_COUNT; ++i) n += weeklyDone(week, i) ? 0 : 1;
    return n;
}

bool SaveData::weeklyComplete(int week, int idx) {
    if (weeklyWeek_ != week) { weeklyWeek_ = week; weeklyMask_ = 0; }
    if (idx < 0 || idx >= WEEKLY_COUNT || (weeklyMask_ & (1u << idx))) return false;
    weeklyMask_ |= 1u << idx;
    if (weeklyMask_ != (1u << WEEKLY_COUNT) - 1) return false;
    bonusHints_ += 5;
    const int diff = dayNumber(week) - dayNumber(wStreakLast_);
    wStreak_ = (wStreakLast_ != 0 && diff == 7) ? wStreak_ + 1 : 1;
    wStreakLast_ = week;
    if (wStreak_ > wStreakBest_) wStreakBest_ = wStreak_;
    ++weeksPlayed_;
    return true;
}

int SaveData::weeklyStreakCurrent(int week) const {
    if (wStreakLast_ == 0) return 0;
    return dayNumber(week) - dayNumber(wStreakLast_) <= 7 ? wStreak_ : 0;
}

int SaveData::streakCurrent(int ymd) const {
    if (streakLast_ == 0) return 0;
    return dayNumber(ymd) - dayNumber(streakLast_) <= 1 ? streak_ : 0; 
}

int SaveData::ttBest(int size, int seconds) const {
    auto it = tt_.find(size * 10000 + seconds);
    return it == tt_.end() ? 0 : it->second;
}

bool SaveData::ttUpdate(int size, int seconds, int solved) {
    if (solved <= 0) return false;
    int& best = tt_[size * 10000 + seconds];
    if (solved > best) {
        best = solved;
        return true;
    }
    return false;
}
