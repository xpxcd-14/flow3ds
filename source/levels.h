#pragma once

#include <string>
#include <vector>

#include "board.h"

struct Pack {
    std::string file;
    std::string name;
    std::string group;
    int r = 200, g = 200, b = 200;
    std::vector<LevelDef> levels;
};

bool parseLevelLine(const char* line, LevelDef& out);

bool loadPacks(const char* dir, std::vector<Pack>& out);
