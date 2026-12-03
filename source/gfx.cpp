#include "gfx.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace gfx {
namespace {

C2D_TextBuf g_buf = nullptr;
int g_palette = 0;

struct FontSlot {
    C2D_Font font = nullptr;
    float perPx = 1.f / 22.f;  
};
FontSlot g_small, g_med, g_big;

constexpr float EM_SMALL = 16.f, EM_MED = 30.f, EM_BIG = 64.f;

void setupFont(FontSlot& slot, const char* path, float nativeEm) {
    slot.font = C2D_FontLoad(path);
    if (!slot.font) return;
    C2D_FontSetFilter(slot.font, GPU_LINEAR, GPU_LINEAR);
    const float cell = (float)C2D_FontGetInfo(slot.font)->tglp->cellHeight;
    slot.perPx = cell / (30.f * nativeEm);
}

struct FontSel {
    C2D_Font font;
    float scale;
};

FontSel pick(float px) {
    const FontSlot& s = px <= 18.f ? g_small : px <= 45.f ? g_med : g_big;
    return {s.font, px * s.perPx};
}

struct RGB { u8 r, g, b; };

const RGB PALETTES[10][16] = {
    {   // classic
        {255, 0, 0},     {0, 128, 0},     {0, 0, 255},     {238, 238, 0},
        {255, 127, 0},   {0, 255, 255},   {255, 0, 255},   {140, 40, 20},
        {128, 0, 128},   {255, 255, 255}, {160, 160, 160}, {60, 255, 60},
        {0, 128, 128},   {255, 150, 170}, {135, 135, 255}, {255, 255, 150},
    },
    {   // colorblind
        {230, 159, 0},   {86, 180, 233},  {0, 158, 115},   {240, 228, 66},
        {0, 114, 178},   {213, 94, 0},    {204, 121, 167}, {255, 255, 255},
        {150, 150, 150}, {153, 79, 0},    {255, 200, 200}, {120, 255, 200},
        {190, 160, 255}, {255, 255, 160}, {70, 170, 60},   {200, 200, 200},
    },
    {   // "dark matter"
        {165, 20, 20},   {20, 105, 35},   {30, 50, 175},   {145, 20, 115},
        {175, 75, 15},   {15, 130, 145},  {125, 35, 165},  {95, 35, 20},
        {85, 20, 105},   {155, 160, 175}, {95, 100, 110},  {40, 145, 55},
        {15, 95, 95},    {165, 65, 95},   {65, 75, 160},   {125, 95, 50},
    },
    {   // "honeycomb"
        {255, 140, 0},   {255, 220, 0},   {255, 245, 155}, {255, 195, 120},
        {175, 75, 0},    {235, 175, 35},  {120, 50, 10},   {255, 100, 25},
        {215, 135, 55},  {255, 250, 215}, {190, 145, 75},  {245, 205, 85},
        {150, 90, 25},   {255, 165, 90},  {225, 115, 15},  {240, 225, 130},
    },
    {   // "pretty pink"
        {255, 35, 130},  {210, 25, 45},   {255, 155, 205}, {180, 25, 120},
        {255, 105, 95},  {255, 205, 230}, {145, 20, 65},   {255, 85, 165},
        {220, 115, 155}, {255, 240, 245}, {195, 130, 145}, {245, 60, 80},
        {165, 55, 95},   {255, 175, 175}, {215, 75, 185},  {245, 140, 175},
    },
    {   // HOLIDAY GIFT
        {0, 145, 55},    {225, 25, 35},   {255, 175, 85},  {250, 250, 250},
        {135, 240, 45},  {95, 225, 215},  {185, 25, 75},   {145, 75, 30},
        {240, 200, 50},  {200, 235, 255}, {15, 95, 45},    {255, 115, 125},
        {30, 165, 130},  {255, 220, 175}, {140, 45, 115},  {210, 245, 155},
    },
    {   // blue tones
        {0, 115, 255},   {0, 245, 210},   {115, 75, 255},  {165, 235, 255},
        {0, 165, 135},   {35, 65, 195},   {175, 155, 255}, {0, 195, 255},
        {85, 130, 180},  {135, 255, 230}, {75, 40, 165},   {120, 185, 255},
        {0, 115, 145},   {215, 245, 255}, {55, 105, 255},  {140, 200, 195},
    },
    {   // red tones
        {245, 20, 20},   {255, 115, 65},  {155, 15, 35},   {255, 175, 165},
        {225, 50, 95},   {195, 75, 40},   {115, 15, 20},   {255, 85, 115},
        {180, 95, 85},   {255, 215, 210}, {140, 45, 55},   {255, 145, 115},
        {210, 35, 55},   {240, 125, 145}, {165, 60, 25},   {230, 160, 140},
    },
    {   // green tones
        {30, 215, 65},   {185, 245, 30},  {15, 120, 55},   {155, 255, 185},
        {0, 185, 135},   {125, 165, 35},  {20, 75, 35},    {95, 235, 125},
        {105, 145, 100}, {215, 255, 220}, {55, 110, 75},   {160, 220, 95},
        {0, 140, 105},   {195, 240, 155}, {75, 175, 55},   {130, 205, 165},
    },
    {   // pastel
        {255, 145, 145}, {140, 215, 155}, {145, 175, 255}, {250, 245, 150},
        {255, 190, 130}, {150, 245, 245}, {245, 160, 245}, {205, 155, 140},
        {200, 155, 225}, {250, 250, 250}, {195, 195, 200}, {175, 255, 175},
        {140, 205, 205}, {255, 195, 210}, {185, 185, 255}, {255, 250, 195},
    },
};

void ring(float cx, float cy, float r, float thick, u32 color, u32 bg) {
    circle(cx, cy, Z, r, color);
    circle(cx, cy, Z, r - thick, bg);
}

constexpr float DEG = 3.14159265f / 180.f;

}  // namespace

int init() {
    g_buf = C2D_TextBufNew(8192);
    setupFont(g_small, "romfs:/fonts/roboto16.bcfnt", EM_SMALL);
    setupFont(g_med, "romfs:/fonts/roboto30.bcfnt", EM_MED);
    setupFont(g_big, "romfs:/fonts/roboto64.bcfnt", EM_BIG);
    return (g_small.font ? 1 : 0) + (g_med.font ? 1 : 0) + (g_big.font ? 1 : 0);
}

void shutdown() {
    for (FontSlot* s : {&g_small, &g_med, &g_big}) {
        if (s->font) C2D_FontFree(s->font);
        s->font = nullptr;
    }
    if (g_buf) C2D_TextBufDelete(g_buf);
    g_buf = nullptr;
}

void beginFrame() { C2D_TextBufClear(g_buf); }

void text(float x, float yc, float px, u32 color, Align align, const char* fmt, ...) {
    char buf[200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);

    const FontSel f = pick(px);
    C2D_Text t;
    C2D_TextFontParse(&t, f.font, g_buf, buf);
    C2D_TextOptimize(&t);
    float w = 0, h = 0;
    C2D_TextGetDimensions(&t, f.scale, f.scale, &w, &h);
    if (align == CENTER) x -= w * 0.5f;
    else if (align == RIGHT) x -= w;
    C2D_DrawText(&t, C2D_WithColor, x, yc - h * 0.5f, Z, f.scale, f.scale, faded(color));
}

float textWidth(float px, const char* str) {
    const FontSel f = pick(px);
    C2D_Text t;
    C2D_TextFontParse(&t, f.font, g_buf, str);
    float w = 0, h = 0;
    C2D_TextGetDimensions(&t, f.scale, f.scale, &w, &h);
    return w;
}

void titleText(float cx, float yc, float px, const char* str, const u32* colors, int nColors, float maxWidth) {
    const int n = (int)strlen(str);
    if (n == 0 || n > 31 || nColors <= 0) return;
    float total = textWidth(px, str);
    if (maxWidth > 0.f && total > maxWidth) {  // width is proportional to the size.
        px *= maxWidth / total;
        total = maxWidth;
    }
    const FontSel f = pick(px);
    const float x0 = cx - total * 0.5f;
    int ci = 0;  
    for (int i = 0; i < n; ++i) {
        if (str[i] == ' ') continue;
        char prefix[40];
        memcpy(prefix, str, (size_t)i);
        prefix[i] = '\0';
        const float off = (i == 0) ? 0.f : textWidth(px, prefix);
        char one[2] = {str[i], '\0'};
        C2D_Text t;
        C2D_TextFontParse(&t, f.font, g_buf, one);
        C2D_TextOptimize(&t);
        float w = 0, h = 0;
        C2D_TextGetDimensions(&t, f.scale, f.scale, &w, &h);
        C2D_DrawText(&t, C2D_WithColor, x0 + off, yc - h * 0.5f, Z, f.scale, f.scale, faded(colors[ci % nColors]));
        ++ci;
    }
}

void setPalette(int index) { g_palette = (index >= 0 && index < 10) ? index : 0; }

u32 flowColor(int i, u8 alpha) {
    const RGB& c = PALETTES[g_palette][i & 15];
    return rgb(c.r, c.g, c.b, alpha);
}

void star(float cx, float cy, float r, u32 color, float inner) {
    float px[10], py[10];
    for (int i = 0; i < 10; ++i) {
        const float ang = -90.f * DEG + i * 36.f * DEG;
        const float rr = (i % 2 == 0) ? r : r * inner;
        px[i] = cx + cosf(ang) * rr;
        py[i] = cy + sinf(ang) * rr;
    }
    for (int i = 0; i < 10; ++i) {
        const int j = (i + 1) % 10;
        tri(cx, cy, color, px[i], py[i], color, px[j], py[j], color, Z);
    }
}

void banner(float x, float y, float w, float h, u32 color) {
    const float d = h * 0.38f, cy = y + h * 0.5f, cx = x + w * 0.5f;
    const float px[6] = {x + d, x + w, x + w - d, x + w, x + d, x};
    const float py[6] = {y, y, cy, y + h, y + h, cy};
    for (int i = 0; i < 6; ++i) {
        const int j = (i + 1) % 6;
        tri(cx, cy, color, px[i], py[i], color, px[j], py[j], color, Z);
    }
}

void stopwatch(float cx, float cy, float r, u32 color, u32 bg) {
    const float u = r / 10.f;
    rect(cx - 1.6f * u, cy - r - 2.6f * u, Z, 3.2f * u, 2.6f * u, color);
    ring(cx, cy, r, 1.6f * u, color, bg);
    rect(cx - 0.8f * u, cy - 6.3f * u, Z, 1.6f * u, 6.3f * u, color);
    tri(cx, cy, color, cx + 4.2f * u, cy - 3.6f * u, color, cx + 5.2f * u, cy - 2.4f * u, color, Z);
}

void icon(Icon ic, float cx, float cy, float r, u32 color, u32 bg) {
    const float u = r / 15.f;  // unit: the icon is designed for r = 15
    ring(cx, cy, r, 2.2f * u, color, bg);
    switch (ic) {
        case Icon::Back:
        case Icon::Prev:  // left arrow
            rect(cx - 5 * u, cy - 1.6f * u, Z, 11 * u, 3.2f * u, color);
            tri(cx - 8.5f * u, cy, color, cx - 1 * u, cy - 6 * u, color, cx - 1 * u, cy + 6 * u, color, Z);
            break;
        case Icon::Next:  // right arrow
            rect(cx - 6 * u, cy - 1.6f * u, Z, 11 * u, 3.2f * u, color);
            tri(cx + 8.5f * u, cy, color, cx + 1 * u, cy - 6 * u, color, cx + 1 * u, cy + 6 * u, color, Z);
            break;
        case Icon::Gear:
            circle(cx, cy, Z, 6.5f * u, color);
            for (int i = 0; i < 8; ++i) {
                const float a = i * 45.f * DEG;
                circle(cx + cosf(a) * 7.8f * u, cy + sinf(a) * 7.8f * u, Z, 2.2f * u, color);
            }
            circle(cx, cy, Z, 2.8f * u, bg);
            break;
        case Icon::Restart: {
            // two bows with an arrow: a ring with two gaps (at -70 to -30 degrees and 110 to 150 degrees)
            circle(cx, cy, Z, 8.5f * u, color);
            circle(cx, cy, Z, 5.8f * u, bg);
            for (int k = 0; k < 2; ++k) {
                const float a0 = (-70.f + 180.f * k) * DEG, a1 = (-28.f + 180.f * k) * DEG;
                tri(cx, cy, bg, cx + cosf(a0) * 11 * u, cy + sinf(a0) * 11 * u, bg,
                                 cx + cosf(a1) * 11 * u, cy + sinf(a1) * 11 * u, bg, Z);
                const float bx = cx + cosf(a0) * 7.2f * u, by = cy + sinf(a0) * 7.2f * u;
                const float tx = -sinf(a0), ty = cosf(a0);
                const float rx = cosf(a0), ry = sinf(a0);
                tri(bx + tx * 5.5f * u, by + ty * 5.5f * u, color, bx + rx * 4.2f * u, by + ry * 4.2f * u,
                                 color, bx - rx * 4.2f * u, by - ry * 4.2f * u, color, Z);
            }
            break;
        }
        case Icon::Hint:
            text(cx, cy - 0.5f * u, 22.f * u, color, CENTER, "?");
            break;
    }
}

}  // namespace gfx
