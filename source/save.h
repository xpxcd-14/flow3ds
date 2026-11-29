#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

struct LevelRecord {
    bool completed = false;
    bool perfect = false;    
    uint32_t bestMoves = 0;  
    uint32_t bestMs = 0;     
};

class SaveData {
public:
    void load(const char* path);
    bool save(const char* path) const;

    LevelRecord get(const std::string& pack, int level) const;
    void update(const std::string& pack, int level, bool perfect, uint32_t moves, uint32_t ms);
    int completed(const std::string& pack) const;  
    int stars(const std::string& pack) const;      

    int hintsAvailable(int starsTotal) const;
    void useHint() { ++hintsUsed_; }
    int hintsUsed() const { return (int)hintsUsed_; }

    void dailySync(int ymd);                 
    bool dailyDone(int ymd, int idx) const;
    int dailyRemaining(int ymd) const;       

    bool dailyComplete(int ymd, int idx);
    int streakCurrent(int ymd) const;
    int streakBest() const { return streakBest_; }
    int daysPlayed() const { return daysPlayed_; }
    bool weeklyDone(int week, int idx) const;
    int weeklyRemaining(int week) const;
    bool weeklyComplete(int week, int idx);
    int weeklyStreakCurrent(int week) const;
    int weeklyStreakBest() const { return wStreakBest_; }
    int weeksPlayed() const { return weeksPlayed_; }
    int ttBest(int size, int seconds) const;
    bool ttUpdate(int size, int seconds, int solved);

private:
    std::map<std::string, std::vector<LevelRecord>> data_;
    uint32_t hintsUsed_ = 0;
    uint32_t bonusHints_ = 0;
    int dailyDate_ = 0;
    int dailyMask_ = 0;
    int streakLast_ = 0, streak_ = 0, streakBest_ = 0, daysPlayed_ = 0;
    int weeklyWeek_ = 0;
    unsigned weeklyMask_ = 0;
    int wStreakLast_ = 0, wStreak_ = 0, wStreakBest_ = 0, weeksPlayed_ = 0;
    std::map<int, int> tt_;
};
