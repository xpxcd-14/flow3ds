#pragma once

#include <cstdint>
#include <vector>

#include "gen.h"  // Rng

namespace bgsim {

constexpr float CANVAS_W = 400.f;                  
constexpr float TOP_H = 240.f;
constexpr float GAP = 24.f;                        
constexpr float BOT_Y0 = TOP_H + GAP;              
constexpr float BOT_X0 = 40.f;                     
constexpr float CANVAS_H = BOT_Y0 + 240.f;

constexpr float THICKNESS = 24.f;                  
constexpr float ALPHA = 0.14f;                    
constexpr float MIN_LEN = 130.f, MAX_LEN = 300.f; 
constexpr float MIN_SPEED = 34.f, MAX_SPEED = 56.f;  

constexpr int H_TOP = 4;     
constexpr int H_BOTTOM = 3;  
constexpr int V_LINES = 5;   
constexpr int COLOR_CHOICES = 8;  

struct Line {
    bool horizontal;
    float lane;   
    float pos;    
    float len;
    float speed;  
    int dir;      
    int color;    
};

class Sim {
public:
    explicit Sim(uint64_t seed = 1);
    void update(float dtSec);  
    const std::vector<Line>& lines() const { return lines_; }
    int bounces() const { return bounces_; }  

private:
    float frand() { return (float)rng_.next() / 4294967296.f; }
    void randomizeAttributes(Line& l);  
    void addLane(bool horizontal, float lane);

    Rng rng_;
    std::vector<Line> lines_;
    int bounces_ = 0;
};

}  // namespace bgsim
