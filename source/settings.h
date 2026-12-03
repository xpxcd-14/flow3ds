#pragma once

struct Settings {
    bool sound = true;
    int language = 0;  
    int palette = 0;   
    bool bg = true;
    bool labels = false;
    
    void load(const char* path);
    bool save(const char* path) const;
};

constexpr int PALETTE_COUNT = 10;
constexpr int LANGUAGE_COUNT = 2;
