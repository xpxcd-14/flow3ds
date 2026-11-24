#include "bgsim.h"

#include <algorithm>

namespace bgsim {

void Sim::randomizeAttributes(Line& l) {
    l.len = MIN_LEN + frand() * (MAX_LEN - MIN_LEN);
    l.speed = MIN_SPEED + frand() * (MAX_SPEED - MIN_SPEED);
    l.color = rng_.range(COLOR_CHOICES);
}

void Sim::addLane(bool horizontal, float lane) {
    Line l{};
    l.horizontal = horizontal;
    l.lane = lane;
    randomizeAttributes(l);
    l.dir = rng_.range(2) == 0 ? -1 : 1;
    const float limit = horizontal ? CANVAS_W : CANVAS_H;
    l.pos = -l.len + frand() * (limit + l.len);  
    lines_.push_back(l);
}

Sim::Sim(uint64_t seed) : rng_(seed) {
    const float m = THICKNESS * 0.5f + 4.f;
    auto spread = [&](bool horizontal, float lo, float hi, int n) {
        for (int i = 0; i < n; ++i) {
            const float jitter = ((float)rng_.range(61) - 30.f) / 100.f;  
            addLane(horizontal, lo + (hi - lo) * ((float)i + 0.5f + jitter) / (float)n);
        }
    };
    spread(true, m, TOP_H - m, H_TOP);                        
    spread(true, BOT_Y0 + m, CANVAS_H - m, H_BOTTOM);         
    spread(false, m, CANVAS_W - m, V_LINES);                  
}

void Sim::update(float dtSec) {
    dtSec = std::max(0.f, std::min(dtSec, 0.1f));  
    for (Line& l : lines_) {
        l.pos += (float)l.dir * l.speed * dtSec;
        const float limit = l.horizontal ? CANVAS_W : CANVAS_H;
        if (l.dir < 0 && l.pos + l.len <= 0.f) {  
            l.dir = 1;
            randomizeAttributes(l);
            l.pos = -l.len;
            ++bounces_;
        } else if (l.dir > 0 && l.pos >= limit) {
            l.dir = -1;
            randomizeAttributes(l);
            l.pos = limit;
            ++bounces_;
        }
    }
}

}  // namespace bgsim
