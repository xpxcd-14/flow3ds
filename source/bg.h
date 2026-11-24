#pragma once

#include <cstdint>

constexpr bool BG_ENABLED = true;
constexpr bool BG_PAUSE_WHILE_PLAYING = false;

namespace bg {
void init(uint64_t seed);
void update(float dtSec);
void draw(bool bottomScreen); 
}  // namespace bg
