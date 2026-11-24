#pragma once

#include <cmath>

namespace anim {

// star bottom screen
constexpr int STAR_IN_MS = 130;     
constexpr int STAR_HOLD_MS = 200;
constexpr int STAR_OUT_MS = 270;    
constexpr int STAR_TOTAL_MS = STAR_IN_MS + STAR_HOLD_MS + STAR_OUT_MS;
constexpr float STAR_MAX_ALPHA = 0.32f;  

// opacity (0..STAR_MAX_ALPHA) of the star, t = ms since win.
inline float boardStarAlpha(int t) {
    if (t <= 0 || t >= STAR_TOTAL_MS) return 0.f;
    float k;
    if (t < STAR_IN_MS) k = (float)t / STAR_IN_MS;
    else if (t < STAR_IN_MS + STAR_HOLD_MS) k = 1.f;
    else k = 1.f - (float)(t - STAR_IN_MS - STAR_HOLD_MS) / STAR_OUT_MS;
    return k * STAR_MAX_ALPHA;
}

// star and text up screen (when star dissapears)
constexpr int RESULT_FADE_MS = 250;
inline float resultAlpha(int t) {  
    if (t <= STAR_TOTAL_MS) return 0.f;
    if (t >= STAR_TOTAL_MS + RESULT_FADE_MS) return 1.f;
    return (float)(t - STAR_TOTAL_MS) / RESULT_FADE_MS;
}

// board spin w level change (bottom screen)
constexpr int FLIP_MS = 450;
inline bool flipDone(int t) { return t >= FLIP_MS; }
inline bool flipShowsNew(int t) { return t * 2 >= FLIP_MS; } 
inline float flipScaleX(int t) {
    if (t <= 0 || t >= FLIP_MS) return 1.f;
    return std::fabs(std::cos(3.14159265f * (float)t / FLIP_MS));
}

// screen transition
constexpr int PAGE_FADE_MS = 500;
inline float pageFade(int t) {
    if (t <= 0) return 0.f;
    if (t >= PAGE_FADE_MS) return 1.f;
    return (float)t / PAGE_FADE_MS;
}

// main menu fade animation
constexpr int STAGGER_STEP_MS = 140;
constexpr int STAGGER_FADE_MS = 350;
inline float staggerAlpha(int t, int index) {
    const int k = t - index * STAGGER_STEP_MS;
    if (k <= 0) return 0.f;
    if (k >= STAGGER_FADE_MS) return 1.f;
    return (float)k / STAGGER_FADE_MS;
}
inline int staggerTotalMs(int count) { return (count > 0 ? (count - 1) * STAGGER_STEP_MS : 0) + STAGGER_FADE_MS; }

}  // namespace anim
