#include "save.h"
#include "gen.h"
#include <cstdio>
#include <cstring>

void SaveData::load(const char* path) {
    data_.clear();
    hintsUsed_ = 0;
    bonusHints_ = 0;
    dailyDate_ = 0;
    dailyMask_ = 0;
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
                if (fscanf(f, "%d %d", &d, &m) == 2) { dailyDate_ = d; dailyMask_ = m & ((1 << DAILY_COUNT) - 1); }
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
    FILE* f = fopen(path, "w");
    if (!f) return false;
    fprintf(f, "FFSAVE 2\n@hints %u\n@bonus %u\n@daily %d %d\n", (unsigned)hintsUsed_, (unsigned)bonusHints_,
            dailyDate_, dailyMask_);
    for (const auto& kv : tt_) fprintf(f, "@tt %d %d %d\n", kv.first / 10000, kv.first % 10000, kv.second);
    for (const auto& kv : data_)
        for (size_t i = 0; i < kv.second.size(); ++i) {
            const LevelRecord& r = kv.second[i];
            if (!r.completed) continue;
            fprintf(f, "%s %d %d %d %u %u\n", kv.first.c_str(), (int)i, 1, r.perfect ? 1 : 0,
                    (unsigned)r.bestMoves, (unsigned)r.bestMs);
        }
    fclose(f);
    return true;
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
    return dailyDate_ == ymd && idx >= 0 && idx < DAILY_COUNT && (dailyMask_ & (1 << idx)) != 0;
}

int SaveData::dailyRemaining(int ymd) const {
    int n = 0;
    for (int i = 0; i < 8; ++i) n += dailyDone(ymd, i) ? 0 : 1;
    return n;
}

bool SaveData::dailyComplete(int ymd, int idx) {
    dailySync(ymd);
    if (idx < 0 || idx >= DAILY_COUNT || (dailyMask_ & (1 << idx))) return false;
    dailyMask_ |= 1 << idx;
    if (dailyMask_ == (1 << DAILY_COUNT) - 1) {
        ++bonusHints_;
        return true;
    }
    return false;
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
