#pragma once

#include <3ds.h>
#include <citro2d.h>

namespace gfx {

constexpr int TOP_W = 400;
constexpr int BOT_W = 320;
constexpr int SCR_H = 240;
constexpr float Z = 0.5f;

inline u32 rgb(u8 r, u8 g, u8 b, u8 a = 255) { return C2D_Color32(r, g, b, a); }

inline u32 withAlpha(u32 color, float a) {
    a = a < 0.f ? 0.f : a > 1.f ? 1.f : a;
    return (color & 0x00FFFFFFu) | ((u32)((float)(color >> 24) * a) << 24);
}

inline float g_fade = 1.f;
inline void setFade(float f) { g_fade = f < 0.f ? 0.f : f > 1.f ? 1.f : f; }
inline u32 faded(u32 c) { return g_fade >= 1.f ? c : withAlpha(c, g_fade); }

inline bool rect(float x, float y, float z, float w, float h, u32 c) { return C2D_DrawRectSolid(x, y, z, w, h, faded(c)); }
inline bool circle(float x, float y, float z, float r, u32 c) { return C2D_DrawCircleSolid(x, y, z, r, faded(c)); }
inline bool tri(float x0, float y0, u32 c0, float x1, float y1, u32 c1, float x2, float y2, u32 c2, float z) {
    return C2D_DrawTriangle(x0, y0, faded(c0), x1, y1, faded(c1), x2, y2, faded(c2), z);
}

int init();
void shutdown();
void beginFrame();

enum Align { LEFT, CENTER, RIGHT };

__attribute__((format(printf, 6, 7))) void text(float x, float yCenter, float px, u32 color, Align align,
                                                  const char* fmt, ...);
float textWidth(float px, const char* str);
void titleText(float cx, float yCenter, float px, const char* str, const u32* colors, int nColors,
               float maxWidth = 0.f);

// color palettes
void setPalette(int index);
u32 flowColor(int i, u8 alpha = 255);

void star(float cx, float cy, float r, u32 color, float inner = 0.45f);

// main menu daily level ribbon
void banner(float x, float y, float w, float h, u32 color);
void stopwatch(float cx, float cy, float r, u32 color, u32 bg);

enum class Icon { Back, Prev, Next, Restart, Gear, Hint };
// round icon with a border; 'bg' should be the background color (used to "clear out" the interior).
void icon(Icon ic, float cx, float cy, float r, u32 color, u32 bg);

}  // namespace gfx
