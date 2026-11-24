#include "bg.h"

#include <3ds.h>
#include <citro2d.h>

#include <cmath>

#include "bgsim.h"
#include "gfx.h"

namespace {

bgsim::Sim g_sim;

const int COLOR_INDEX[bgsim::COLOR_CHOICES] = {0, 1, 2, 3, 4, 5, 6, 9};

constexpr float DEG = 3.14159265f / 180.f;

void halfDisc(float cx, float cy, float r, float startDeg, u32 c) {
    constexpr int N = 6;
    for (int k = 0; k < N; ++k) {
        const float a0 = (startDeg + 180.f * (float)k / N) * DEG, a1 = (startDeg + 180.f * (float)(k + 1) / N) * DEG;
        C2D_DrawTriangle(cx, cy, c, cx + cosf(a0) * r, cy + sinf(a0) * r, c, cx + cosf(a1) * r, cy + sinf(a1) * r, c, gfx::Z);
    }
}

void capsuleH(float x0, float y, float len, float r, u32 c) {
    if (len < 2 * r) len = 2 * r;
    C2D_DrawRectSolid(x0 + r, y - r, gfx::Z, len - 2 * r, 2 * r, c);
    halfDisc(x0 + r, y, r, 90.f, c);            
    halfDisc(x0 + len - r, y, r, -90.f, c);     
}

void capsuleV(float y0, float x, float len, float r, u32 c) {
    if (len < 2 * r) len = 2 * r;
    C2D_DrawRectSolid(x - r, y0 + r, gfx::Z, 2 * r, len - 2 * r, c);
    halfDisc(x, y0 + r, r, 180.f, c);           
    halfDisc(x, y0 + len - r, r, 0.f, c);       
}

}  // namespace

namespace bg {

void init(uint64_t seed) { g_sim = bgsim::Sim(seed); }

void update(float dtSec) {
    if (BG_ENABLED) g_sim.update(dtSec);
}

void draw(bool bottomScreen) {
    if (!BG_ENABLED) return;
    const float ox = bottomScreen ? -bgsim::BOT_X0 : 0.f, oy = bottomScreen ? -bgsim::BOT_Y0 : 0.f;
    const float sw = bottomScreen ? 320.f : 400.f, sh = 240.f;
    const float r = bgsim::THICKNESS * 0.5f;
    for (const bgsim::Line& l : g_sim.lines()) {
        const u32 c = gfx::flowColor(COLOR_INDEX[l.color], (u8)(bgsim::ALPHA * 255.f));
        if (l.horizontal) {
            const float y = l.lane + oy, x0 = l.pos + ox;
            if (y + r < 0 || y - r > sh || x0 + l.len < 0 || x0 > sw) continue; 
            capsuleH(x0, y, l.len, r, c);
        } else {
            const float x = l.lane + ox, y0 = l.pos + oy;
            if (x + r < 0 || x - r > sw || y0 + l.len < 0 || y0 > sh) continue;
            capsuleV(y0, x, l.len, r, c);
        }
    }
}

}  // namespace bg
