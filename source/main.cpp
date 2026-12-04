// main.cpp - flow3ds: Flow Free for Nintendo 3DS (libctru + citro2d)

#include <3ds.h>
#include <citro2d.h>

#include <sys/stat.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

#include "anim.h"
#include "audio.h"
#include "bg.h"
#include "board.h"
#include "gen.h"
#include "gfx.h"
#include "levels.h"
#include "listmenu.h"
#include "modes.h"
#include "save.h"
#include "settings.h"
#include "texts.h"

using gfx::CENTER;
using gfx::LEFT;
using gfx::RIGHT;
using gfx::rgb;

namespace {

// ----------------------------------------------------------------
constexpr int TOP_W = gfx::TOP_W;
constexpr int BOT_W = gfx::BOT_W;
constexpr int SCR_H = gfx::SCR_H;
constexpr float Z = gfx::Z;

const char* const VERSION_TEXT = "v1.1";
const char* const SAVE_ROOT = "sdmc:/3ds";
const char* const SAVE_DIR = "sdmc:/3ds/flowfree3ds";
const char* const SAVE_FILE = "sdmc:/3ds/flowfree3ds/save.txt";
const char* const SETTINGS_FILE = "sdmc:/3ds/flowfree3ds/settings.txt";

// main menu: vertical position (center) and size of each option
constexpr int MENU_COUNT = 5;
const float MENU_Y[MENU_COUNT] = {40.f, 80.f, 116.f, 152.f, 188.f};
const float MENU_PX[MENU_COUNT] = {37.f, 22.f, 22.f, 22.f, 22.f};

// level selection
constexpr int LV_COLS = 6, LV_ROWS = 5, LV_PER_PAGE = LV_COLS * LV_ROWS;
constexpr int LV_BTN = 40;                      // button side (square)
constexpr int LV_CELL_W = 48, LV_CELL_H = 46;   // spacing between buttons
constexpr int LV_X0 = (320 - ((LV_COLS - 1) * LV_CELL_W + LV_BTN)) / 2;  // centered grid
constexpr int LV_Y0 = (240 - ((LV_ROWS - 1) * LV_CELL_H + LV_BTN)) / 2;
// PROGRESSION
inline int lvCols(const Pack& p) { return p.group == "Progression" ? 5 : LV_COLS; }
inline int lvPerPage(const Pack& p) { return lvCols(p) * LV_ROWS; }
inline int lvX0(int cols) { return (320 - ((cols - 1) * LV_CELL_W + LV_BTN)) / 2; }

// daily puzzles 4 buttons
constexpr int DAILY_COLS = 4;
constexpr int DAILY_BTN_X0 = (320 - ((DAILY_COLS - 1) * LV_CELL_W + LV_BTN)) / 2;
inline int dailyRows(int n) { return (n + DAILY_COLS - 1) / DAILY_COLS; }
inline int dailyY0(int n) { return (240 - ((dailyRows(n) - 1) * LV_CELL_H + LV_BTN)) / 2; }

// game
constexpr int HUD_H = 20;

// options
constexpr int SET_ROWS = 5, SET_Y0 = 30, SET_ROW_H = 38;

const u32 COL_BG = rgb(0, 0, 0);
const u32 COL_TEXT = rgb(255, 255, 255);
const u32 COL_DIM = rgb(150, 150, 150);
const u32 COL_OFF = rgb(80, 80, 80);
const u32 COL_YELLOW = rgb(240, 240, 0);
const u32 COL_ACCENT = rgb(120, 220, 255);
const u32 COL_WARN = rgb(255, 140, 0);
const u32 COL_STAR_ON = rgb(235, 235, 235);
const u32 COL_STAR_OFF = rgb(70, 70, 70);
const u32 COL_GREEN = rgb(25, 175, 25);
const u32 COL_RED = rgb(240, 15, 15);
const u32 COL_BLUE = rgb(40, 110, 255);

// title letters colors
u32 TITLE_CYCLE[5] = {rgb(255, 0, 0), rgb(0, 128, 0), rgb(0, 0, 255), rgb(238, 238, 0), rgb(255, 127, 0)};
bool g_colorLabels = false;

const u32 SIZE_COLORS[5] = {rgb(255, 0, 0), rgb(0, 128, 0), rgb(0, 0, 255), rgb(238, 238, 0), rgb(255, 127, 0)};

// --------------------------------------------------------------------
enum class Screen { Menu, Packs, Levels, Play, Settings, TimeTrial, Daily, Weekly };
enum class Mode { Free, Daily, Weekly, Trial };

struct Game {
    std::vector<Pack> packs;
    SaveData save;
    Settings settings;

    Screen screen = Screen::Menu;
    Screen settingsReturn = Screen::Menu;
    u64 fadeStart = 0;       // fade in
    u64 menuAppearStart = 0; // main menu fade in animation when opening game for first time
    bool menuStagger = true;
    u64 lastMs = 0;
    float dtMs = 0.f;

    int menuSel = 0;
    int packSel = 0, levelSel = 0, settingsSel = 0, ttSel = 0, dailySel = 0;
    ListMenu packList, ttList;

    // game (any mode)
    Mode mode = Mode::Free;
    Board board;
    bool won = false;  // 100% level / time's up: victory animation
    bool perfect = false;
    u64 winStart = 0;
    int streak = 0;

    // board spin
    bool flipping = false;
    u64 flipStart = 0;
    Board flipFrom;

    // daily puzzles
    int dailyIdx = 0;
    bool dailyEarnedHint = false;

    int weeklySel = 0, weeklyIdx = 0;
    bool weeklyEarnedHint = false;

    // time trial
    int ttSizeIdx = 0, ttDurIdx = 0;
    int ttSolved = 0;
    bool ttNewRecord = false;
    TrialClock clock;
    uint64_t ttSeed = 1;
    int ttCounter = 0;
};

const Pack& curPack(const Game& g) { return g.packs[g.packSel]; }

int todayYmd() { return ymdFromEpoch((long long)time(nullptr)); }

int todayWeek() { return weekStart(todayYmd()); }

int totalStars(const Game& g) {
    int n = 0;
    for (const Pack& p : g.packs) n += g.save.stars(p.file);
    return n;
}

int hintsLeft(const Game& g) { return g.save.hintsAvailable(totalStars(g)); }

bool packAllPerfect(const Game& g, const Pack& p) {
    return !p.levels.empty() && g.save.stars(p.file) == (int)p.levels.size();
}

u32 packColor(const Pack& p, float f = 1.f, u8 a = 255) {
    return rgb((u8)(p.r * f), (u8)(p.g * f), (u8)(p.b * f), a);
}

u32 scaleColor(u32 c, float f) {
    return rgb((u8)((c & 255) * f), (u8)(((c >> 8) & 255) * f), (u8)(((c >> 16) & 255) * f), (u8)(c >> 24));
}

int firstPendingLevel(const Game& g) {
    const Pack& p = curPack(g);
    for (int i = 0; i < (int)p.levels.size(); ++i)
        if (!g.save.get(p.file, i).completed) return i;
    return 0;
}

void saveSettings(const Game& g) { g.settings.save(SETTINGS_FILE); }

void applySettings(const Game& g) {
    audio::setEnabled(g.settings.sound);
    setLanguage((Lang)g.settings.language);
    gfx::setPalette(g.settings.palette);
    for (int i = 0; i < 5; ++i) TITLE_CYCLE[i] = gfx::flowColor(i);
    g_colorLabels = g.settings.labels;
}

// fade in
void goTo(Game& g, Screen s) {
    g.screen = s;
    g.fadeStart = osGetTime();
}

// ----------------------------------------------------------- lists (menu)
bool sectionAllPerfect(const Game& g, int firstPack) {
    const std::string& grp = g.packs[firstPack].group;
    for (int i = firstPack; i < (int)g.packs.size() && g.packs[i].group == grp; ++i)
        if (!packAllPerfect(g, g.packs[i])) return false;
    return true;
}

void buildPackList(Game& g) {
    g.packList.clear();
    std::string last;
    bool first = true;
    for (int i = 0; i < (int)g.packs.size(); ++i) {
        const Pack& p = g.packs[i];
        if (first || p.group != last) {
            if (!p.group.empty()) g.packList.addHeader(i);
            last = p.group;
            first = false;
        }
        g.packList.addItem(i);
    }
}

void buildTrialList(Game& g) {
    g.ttList.clear();
    for (int s = 0; s < TT_SIZE_COUNT; ++s) {
        g.ttList.addHeader(s);
        for (int d = 0; d < TT_DURATION_COUNT; ++d) g.ttList.addItem(ttRowId(s, d));
    }
}

u32 trialSizeColor(int sizeIdx) {
    static const u32 COLORS[5] = {COL_GREEN, COL_RED, COL_BLUE, COL_YELLOW, COL_WARN};
    return COLORS[sizeIdx % 5];
}

// define a list: hdr(id) -> {text, color, star}; item(id) -> {text, right-side text, color, star}
struct HeaderView { std::string text; u32 color; bool star; };
struct ItemView { std::string left, right; u32 color; bool star; };

template <class HeaderFn, class ItemFn>
void drawList(const ListMenu& lm, int sel, HeaderFn hdr, ItemFn item) {
    for (const ListRow& r : lm.rows()) {
        const float y = r.y - lm.scroll();
        if (r.header) {
            if (y + ListMenu::HEADER_H < 0 || y > SCR_H) continue;
            const HeaderView v = hdr(r.id);
            gfx::rect(0, y, Z, BOT_W, ListMenu::HEADER_H, scaleColor(v.color, 0.38f));
            gfx::rect(0, y + ListMenu::HEADER_H - 2, Z, BOT_W, 2, v.color);
            gfx::text(22, y + ListMenu::HEADER_H / 2 - 1, 21, COL_TEXT, LEFT, "%s", v.text.c_str());
            if (v.star) gfx::star(298, y + ListMenu::HEADER_H / 2 - 1, 9.f, COL_STAR_ON);
        } else {
            if (y + ListMenu::ITEM_H < 0 || y > SCR_H) continue;
            const ItemView v = item(r.id);
            if (r.id == sel) gfx::rect(0, y, Z, BOT_W, ListMenu::ITEM_H, rgb(255, 255, 255, 30));
            const float cy = y + ListMenu::ITEM_H / 2;
            gfx::text(22, cy, 21, v.color, LEFT, "%s", v.left.c_str());
            if (!v.right.empty()) gfx::text(279, cy, 21, rgb(225, 225, 225), RIGHT, "%s", v.right.c_str());
            if (v.star) gfx::star(298, cy, 9.f, COL_STAR_ON);
        }
    }
}

// --------------------------------------------------------------------
struct Layout { int cell, ox, oy; };

Layout boardLayout(const Board& b) {
    Layout l;
    l.cell = std::min(312 / b.width(), (SCR_H - HUD_H - 4) / b.height());
    l.ox = (BOT_W - l.cell * b.width()) / 2;
    l.oy = HUD_H + (SCR_H - HUD_H - l.cell * b.height()) / 2;
    return l;
}

bool pickCell(const Layout& l, const Board& b, int tx, int ty, int& cx, int& cy) {
    const int rx = tx - l.ox, ry = ty - l.oy;
    if (rx < 0 || ry < 0) return false;
    cx = rx / l.cell;
    cy = ry / l.cell;
    return cx < b.width() && cy < b.height();
}

const u32 GRID_GREEN = rgb(66, 102, 62);
const u32 GRID_RED = rgb(102, 62, 62);
const u32 GRID_BLUE = rgb(62, 75, 102);
u32 g_gridColor = GRID_GREEN;  // set in drawBottomPlay

u32 gridColorForPack(const Pack& p) {
    if (p.b > p.r && p.b > p.g) return GRID_BLUE;
    if (p.r > p.g && p.r > p.b) return GRID_RED;
    return GRID_GREEN;
}

u32 labelTextColor(u32 c) {
    const int lum = (299 * (int)(c & 0xFF) + 587 * (int)((c >> 8) & 0xFF) + 114 * (int)((c >> 16) & 0xFF)) / 1000;
    return lum > 140 ? rgb(0, 0, 0) : rgb(255, 255, 255);
}

void drawBoard(const Board& b, const Layout& L) {
    const int w = b.width(), h = b.height(), cs = L.cell;
    const float bw = (float)(cs * w), bh = (float)(cs * h);
    const u32 gridCol = g_gridColor;

    gfx::rect((float)L.ox, (float)L.oy, Z, bw, bh, rgb(0, 0, 0, 150));  // translucent: the lines in the background are visible

    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const int o = b.ownerAt(x, y);
            if (o >= 0)
                gfx::rect((float)(L.ox + x * cs), (float)(L.oy + y * cs), Z, (float)cs, (float)cs,
                                  gfx::flowColor(o, 80));
        }

    // grid: all lines (including the border) are 1 px thick; the outermost lines lie within the board
    for (int i = 0; i <= w; ++i)
        gfx::rect((float)(L.ox + (i == w ? w * cs - 1 : i * cs)), (float)L.oy, Z, 1, bh, gridCol);
    for (int j = 0; j <= h; ++j)
        gfx::rect((float)L.ox, (float)(L.oy + (j == h ? h * cs - 1 : j * cs)), Z, bw, 1, gridCol);

    auto center = [&](const Point& p, float& fx, float& fy) {
        fx = L.ox + p.x * cs + cs * 0.5f;
        fy = L.oy + p.y * cs + cs * 0.5f;
    };

    // pipes
    const float t = cs * 0.33f;
    for (int c = 0; c < b.numFlows(); ++c) {
        const auto& p = b.path(c);
        const u32 col = gfx::flowColor(c);
        float px = 0, py = 0;
        for (size_t i = 0; i < p.size(); ++i) {
            float fx, fy;
            center(p[i], fx, fy);
            gfx::circle(fx, fy, Z, t * 0.5f, col);
            if (i > 0) {
                if (p[i].y == p[i - 1].y)
                    gfx::rect(std::min(px, fx), fy - t * 0.5f, Z, std::fabs(fx - px), t, col);
                else
                    gfx::rect(fx - t * 0.5f, std::min(py, fy), Z, t, std::fabs(fy - py), col);
            }
            px = fx;
            py = fy;
        }
    }

    // color dots
    for (int c = 0; c < b.numFlows(); ++c) {
        const FlowDef& d = b.flowDef(c);
        const u32 dotCol = gfx::flowColor(c);
        for (const Point& e : {d.a, d.b}) {
            float fx, fy;
            center(e, fx, fy);
            gfx::circle(fx, fy, Z, cs * 0.34f, dotCol);
            if (g_colorLabels) gfx::text(fx, fy, cs * 0.58f, labelTextColor(dotCol), CENTER, "%c", 'A' + c);
        }
    }

    // translucent circle at the head of the active stroke
    const int a = b.activeColor();
    if (a >= 0 && !b.path(a).empty()) {
        float fx, fy;
        center(b.path(a).back(), fx, fy);
        gfx::circle(fx, fy, Z, cs * 0.75f, gfx::flowColor(a, 90));
    }
}

// --------------------------------------------------------------------
void resetPlayState(Game& g) {
    g.won = false;
    g.perfect = false;
    g.streak = 0;
    g.dailyEarnedHint = false;
    g.weeklyEarnedHint = false;
    g.ttNewRecord = false;
}

void startLevel(Game& g, int level) {
    g.mode = Mode::Free;
    g.levelSel = level;
    g.board.load(curPack(g).levels[level]);
    resetPlayState(g);
    goTo(g, Screen::Play);
}

void startDaily(Game& g, int idx) {
    g.mode = Mode::Daily;
    g.dailyIdx = idx;
    g.board.load(dailyLevel(todayYmd(), idx));
    resetPlayState(g);
    goTo(g, Screen::Play);
}

void startWeekly(Game& g, int idx) {
    g.mode = Mode::Weekly;
    g.weeklyIdx = idx;
    g.board.load(weeklyLevel(todayWeek(), idx));
    resetPlayState(g);
    goTo(g, Screen::Play);
}

void loadTrialPuzzle(Game& g) {
    LevelDef d;
    generateLevel(TT_SIZES[g.ttSizeIdx], g.ttSeed + (uint64_t)(++g.ttCounter) * 7919ull, d);
    g.board.load(d);
    g.streak = 0;
}

void startTrial(Game& g, int sizeIdx, int durIdx) {
    g.mode = Mode::Trial;
    g.ttSizeIdx = sizeIdx;
    g.ttDurIdx = durIdx;
    g.ttSolved = 0;
    g.ttCounter = 0;
    g.ttSeed = (uint64_t)osGetTime() * 2654435761ull + 17;
    g.clock.reset(TT_SECONDS[durIdx]);
    loadTrialPuzzle(g);
    resetPlayState(g);
    goTo(g, Screen::Play);
}

// skip fade at restart
void skipFade(Game& g) { g.fadeStart = osGetTime() - anim::PAGE_FADE_MS; }

void beginFlip(Game& g) {
    g.flipFrom = g.board;
    g.flipStart = osGetTime();
    g.flipping = true;
}

void flipToLevel(Game& g, int level) {
    beginFlip(g);
    startLevel(g, level);
    skipFade(g);
}

// win (levels and daily)
void finishLevel(Game& g) {
    g.board.endStroke();
    g.won = true;
    g.winStart = osGetTime();
    audio::play(Sfx::WinReset);
    const int moves = g.board.moves();
    g.perfect = true;
    if (g.mode == Mode::Free) {
        g.perfect = isPerfect(moves, g.board.numFlows());
        g.save.update(curPack(g).file, g.levelSel, g.perfect, (uint32_t)moves, 0);
    } else if (g.mode == Mode::Daily) { 
        g.dailyEarnedHint = g.save.dailyComplete(todayYmd(), g.dailyIdx);
    } else {
        g.weeklyEarnedHint = g.save.weeklyComplete(todayWeek(), g.weeklyIdx);
    }
    g.save.save(SAVE_FILE);
}

// time trial ran out of time
void finishTrial(Game& g) {
    g.board.endStroke();
    g.won = true;
    g.perfect = true;
    g.winStart = osGetTime();
    audio::play(Sfx::WinReset);
    g.ttNewRecord = g.save.ttUpdate(TT_SIZES[g.ttSizeIdx], TT_SECONDS[g.ttDurIdx], g.ttSolved);
    g.save.save(SAVE_FILE);
}

// time trial: solved puzzle -> proceed to the next step without stopping the clock (it pauses during the turn)
void trialSolved(Game& g) {
    g.board.endStroke();
    ++g.ttSolved;
    audio::play(Sfx::WinReset);
    beginFlip(g);
    loadTrialPuzzle(g);
}

void handleBoardEvents(Game& g) {
    for (BoardEvent e : g.board.takeEvents()) {
        switch (e) {
            case BoardEvent::Connected:
                audio::play(popSfx(popIndexForStreak(g.streak, g.board.numFlows())));
                ++g.streak;
                break;
            case BoardEvent::Broken: g.streak = 0; break;
            case BoardEvent::CutOther: audio::play(Sfx::WinReset); break;
        }
    }
}

void openSettings(Game& g) {
    g.settingsReturn = g.screen;
    g.settingsSel = 0;
    goTo(g, Screen::Settings);
    audio::play(Sfx::Select);
}

void leavePlay(Game& g) {
    audio::play(Sfx::Back);
    goTo(g, g.mode == Mode::Free ? Screen::Levels : g.mode == Mode::Daily ? Screen::Daily
                                  : g.mode == Mode::Weekly ? Screen::Weekly : Screen::TimeTrial);
}

// --------------------------------------------------------------------
void updateMenu(Game& g, u32 kDown, const touchPosition& t) {
    if (kDown & KEY_SELECT) { openSettings(g); return; }
    if (kDown & KEY_UP) g.menuSel = (g.menuSel + MENU_COUNT - 1) % MENU_COUNT;
    if (kDown & KEY_DOWN) g.menuSel = (g.menuSel + 1) % MENU_COUNT;
    bool open = (kDown & KEY_A) != 0;
    if (kDown & KEY_TOUCH) {
        for (int i = 0; i < MENU_COUNT; ++i) {
            const float lo = i == 0 ? 0.f : (MENU_Y[i - 1] + MENU_Y[i]) / 2;
            const float hi = i == MENU_COUNT - 1 ? (float)SCR_H : (MENU_Y[i] + MENU_Y[i + 1]) / 2;
            if (t.py >= lo && t.py < hi) { g.menuSel = i; open = true; }
        }
    }
    if (!open) return;
    audio::play(Sfx::Select);
    switch (g.menuSel) {
        case 0:
            if (!g.packs.empty()) {
                g.packList.ensureVisible(g.packSel);
                goTo(g, Screen::Packs);
            }
            break;
        case 1:
            g.dailySel = 0;
            for (int i = dailyCount(todayYmd()) - 1; i >= 0; --i)
                if (!g.save.dailyDone(todayYmd(), i)) g.dailySel = i;
            goTo(g, Screen::Daily);
            break;
        case 2:
            g.weeklySel = 0;
            for (int i = WEEKLY_COUNT - 1; i >= 0; --i)
                if (!g.save.weeklyDone(todayWeek(), i)) g.weeklySel = i;
            goTo(g, Screen::Weekly);
            break;
        case 3: goTo(g, Screen::TimeTrial); break;
        default: openSettings(g); break;
    }
}

void updatePacks(Game& g, u32 kDown, const touchPosition& t) {
    if (kDown & KEY_SELECT) { openSettings(g); return; }
    if (kDown & KEY_B) { audio::play(Sfx::Back); goTo(g, Screen::Menu); return; }
    if (g.packs.empty()) return;
    if (kDown & KEY_UP) g.packSel = g.packList.step(g.packSel, -1);
    if (kDown & KEY_DOWN) g.packSel = g.packList.step(g.packSel, +1);
    bool open = (kDown & KEY_A) != 0;
    if (kDown & KEY_TOUCH) {
        const int id = g.packList.itemAt((float)t.py);
        if (id >= 0) { g.packSel = id; open = true; }
    }
    g.packList.ensureVisible(g.packSel);
    if (open) {
        audio::play(Sfx::Select);
        g.levelSel = firstPendingLevel(g);
        goTo(g, Screen::Levels);
    }
}

void updateLevels(Game& g, u32 kDown, const touchPosition& t) {
    const Pack& p = curPack(g);
    const int n = (int)p.levels.size();
    const int cols = lvCols(p), perPage = lvPerPage(p), x0 = lvX0(cols);
    int& sel = g.levelSel;
    if (kDown & KEY_SELECT) { openSettings(g); return; }
    if (kDown & KEY_LEFT) sel = std::max(0, sel - 1);
    if (kDown & KEY_RIGHT) sel = std::min(n - 1, sel + 1);
    if (kDown & KEY_UP) sel = std::max(0, sel - cols);
    if (kDown & KEY_DOWN) sel = std::min(n - 1, sel + cols);
    if (kDown & KEY_L) sel = std::max(0, sel - perPage);
    if (kDown & KEY_R) sel = std::min(n - 1, sel + perPage);
    if (kDown & KEY_B) { audio::play(Sfx::Back); goTo(g, Screen::Packs); return; }

    bool start = (kDown & KEY_A) != 0;
    if (kDown & KEY_TOUCH) {
        const int col = (t.px - x0) / LV_CELL_W;
        const int row = (t.py - LV_Y0) / LV_CELL_H;
        if (t.px >= x0 && t.py >= LV_Y0 && col < cols && row < LV_ROWS) {
            const int idx = (sel / perPage) * perPage + row * cols + col;
            if (idx < n) { sel = idx; start = true; }
        }
    }
    if (start) { audio::play(Sfx::Select); startLevel(g, sel); }
}

void updateTrialMenu(Game& g, u32 kDown, const touchPosition& t) {
    if (kDown & KEY_SELECT) { openSettings(g); return; }
    if (kDown & KEY_B) { audio::play(Sfx::Back); goTo(g, Screen::Menu); return; }
    if (kDown & KEY_UP) g.ttSel = g.ttList.step(g.ttSel, -1);
    if (kDown & KEY_DOWN) g.ttSel = g.ttList.step(g.ttSel, +1);
    bool open = (kDown & KEY_A) != 0;
    if (kDown & KEY_TOUCH) {
        const int id = g.ttList.itemAt((float)t.py);
        if (id >= 0) { g.ttSel = id; open = true; }
    }
    g.ttList.ensureVisible(g.ttSel);
    if (open) {
        audio::play(Sfx::Select);
        startTrial(g, ttSizeIdx(g.ttSel), ttDurIdx(g.ttSel));
    }
}

void updateDailyMenu(Game& g, u32 kDown, const touchPosition& t) {
    if (kDown & KEY_SELECT) { openSettings(g); return; }
    if (kDown & KEY_B) { audio::play(Sfx::Back); goTo(g, Screen::Menu); return; }
    const int ymd = todayYmd(), n = dailyCount(ymd), y0 = dailyY0(n);
    g.dailySel = std::min(g.dailySel, n - 1);
    if (kDown & KEY_LEFT) g.dailySel = std::max(0, g.dailySel - 1);
    if (kDown & KEY_RIGHT) g.dailySel = std::min(n - 1, g.dailySel + 1);
    if (kDown & KEY_UP)   g.dailySel = std::max(0, g.dailySel - DAILY_COLS);
    if (kDown & KEY_DOWN) g.dailySel = std::min(n - 1, g.dailySel + DAILY_COLS);
    bool open = (kDown & KEY_A) != 0;
    if (kDown & KEY_TOUCH) {
        const int col = (t.px - DAILY_BTN_X0) / LV_CELL_W, row = (t.py - y0) / LV_CELL_H;
        if (t.px >= DAILY_BTN_X0 && t.py >= y0 && col < DAILY_COLS && row < dailyRows(n) &&
            row * DAILY_COLS + col < n) {
            g.dailySel = row * DAILY_COLS + col;
            open = true;
        }
    }
    if (open && !g.save.dailyDone(ymd, g.dailySel)) {
        audio::play(Sfx::Select);
        startDaily(g, g.dailySel);
    }
}

void updateWeeklyMenu(Game& g, u32 kDown, const touchPosition& t) {
    if (kDown & KEY_SELECT) { openSettings(g); return; }
    if (kDown & KEY_B) { audio::play(Sfx::Back); goTo(g, Screen::Menu); return; }
    int& sel = g.weeklySel;
    if (kDown & KEY_LEFT) sel = std::max(0, sel - 1);
    if (kDown & KEY_RIGHT) sel = std::min(WEEKLY_COUNT - 1, sel + 1);
    if (kDown & KEY_UP) sel = std::max(0, sel - LV_COLS);
    if (kDown & KEY_DOWN) sel = std::min(WEEKLY_COUNT - 1, sel + LV_COLS);
    bool open = (kDown & KEY_A) != 0;
    if (kDown & KEY_TOUCH) {
        const int col = (t.px - LV_X0) / LV_CELL_W, row = (t.py - LV_Y0) / LV_CELL_H;
        if (t.px >= LV_X0 && t.py >= LV_Y0 && col < LV_COLS && row < LV_ROWS) { sel = row * LV_COLS + col; open = true; }
    }
    if (open && !g.save.weeklyDone(todayWeek(), sel)) {
        audio::play(Sfx::Select);
        startWeekly(g, sel);
    }
}

void updatePlay(Game& g, u32 kDown, u32 kHeld, u32 kUp, const touchPosition& t) {
    const int n = g.mode == Mode::Free ? (int)curPack(g).levels.size() : 0;

    if (g.flipping) {  // nothing is accepted during the turn (and the time-trial clock is paused)
        if (anim::flipDone((int)(osGetTime() - g.flipStart))) g.flipping = false;
        else return;
    }

    if (g.mode == Mode::Trial && !g.won) {
        g.clock.tick(g.dtMs);
        if (g.clock.over) { finishTrial(g); return; }
    }

    if (kDown & KEY_SELECT) { openSettings(g); return; }
    if (kDown & KEY_B) { leavePlay(g); return; }
    if ((kDown & KEY_X) && g.mode != Mode::Trial) {  // in the time trial it does not reset.
        audio::play(Sfx::WinReset);
        if (g.mode == Mode::Free) startLevel(g, g.levelSel);
        else if (g.mode == Mode::Daily) startDaily(g, g.dailyIdx);
        else startWeekly(g, g.weeklyIdx);
        skipFade(g);
        return;
    }
    if (g.mode == Mode::Free) {
        if ((kDown & KEY_L) && g.levelSel > 0) { audio::play(Sfx::Back); flipToLevel(g, g.levelSel - 1); return; }
        if ((kDown & KEY_R) && g.levelSel + 1 < n) { audio::play(Sfx::Select); flipToLevel(g, g.levelSel + 1); return; }
    }

    if (g.won) {
        const bool tap = (kDown & KEY_TOUCH) && osGetTime() - g.winStart > 700;
        if ((kDown & KEY_A) || tap) {
            audio::play(Sfx::Select);
            if (g.mode == Mode::Free) {
                if (g.levelSel + 1 < n) flipToLevel(g, g.levelSel + 1);
                else goTo(g, Screen::Levels);
            } else if (g.mode == Mode::Daily) {
                goTo(g, Screen::Daily);
            } else if (g.mode == Mode::Weekly) {
                goTo(g, Screen::Weekly);
            } else {
                startTrial(g, g.ttSizeIdx, g.ttDurIdx);
                skipFade(g);
            }
        }
        return;
    }

    // hint (solve 1 flow and spend 1 hint)
    if (g.mode != Mode::Trial && (kDown & KEY_Y) && hintsLeft(g) > 0 && g.board.applyHint()) {
        g.save.useHint();
        g.save.save(SAVE_FILE);
    }

    const Layout L = boardLayout(g.board);
    int cx = 0, cy = 0;
    if ((kDown & KEY_TOUCH) && pickCell(L, g.board, t.px, t.py, cx, cy)) {
        if (g.board.beginStroke(cx, cy) && g.mode == Mode::Trial) g.clock.start();  // clock starts with the first stroke.
    }
    if ((kHeld & KEY_TOUCH) && g.board.strokeActive() && pickCell(L, g.board, t.px, t.py, cx, cy))
        g.board.dragTo(cx, cy);
    if (kUp & KEY_TOUCH) g.board.endStroke();

    handleBoardEvents(g);
    if (g.board.solved()) {
        if (g.mode == Mode::Trial) trialSolved(g);
        else finishLevel(g);
    }
}

void changeSetting(Game& g, int row) {
    switch (row) {
        case 0:
            if (audio::info().status == AudioStatus::Ok) {
                g.settings.sound = !g.settings.sound;
                audio::setEnabled(g.settings.sound);
            }
            break;
        case 1: g.settings.language = (g.settings.language + 1) % LANGUAGE_COUNT; break;
        case 2: g.settings.palette = (g.settings.palette + 1) % PALETTE_COUNT; break;
        case 3: g.settings.labels = !g.settings.labels; break;
        case 4: g.settings.bg = !g.settings.bg; break;
    }
    applySettings(g);
    saveSettings(g);
    audio::play(Sfx::Select);
}

void updateSettings(Game& g, u32 kDown, const touchPosition& t) {
    if (kDown & KEY_B) { audio::play(Sfx::Back); goTo(g, g.settingsReturn); return; }
    if (kDown & KEY_UP) g.settingsSel = (g.settingsSel + SET_ROWS - 1) % SET_ROWS;
    if (kDown & KEY_DOWN) g.settingsSel = (g.settingsSel + 1) % SET_ROWS;
    if (kDown & KEY_A) changeSetting(g, g.settingsSel);
    if ((kDown & KEY_TOUCH) && t.py >= SET_Y0) {
        const int row = (t.py - SET_Y0) / SET_ROW_H;
        if (row < SET_ROWS) { g.settingsSel = row; changeSetting(g, row); }
    }
}

// -------------------------------------------------------------------
// top screen of the menus: title, back arrow, and button help.
void drawTopTitle(const char* title, bool backIcon) {
    gfx::titleText(TOP_W / 2.f, 104, 64, title, TITLE_CYCLE, 5, 370.f);
    if (backIcon) {
        gfx::icon(gfx::Icon::Back, 19, 18, 13, COL_TEXT, COL_BG);
        gfx::text(19, 38, 12, COL_DIM, CENTER, "B");
    }
    gfx::text(90, 226, 15, COL_TEXT, CENTER, "%s", tr(S::MenuUpDown));
    gfx::text(198, 226, 15, COL_TEXT, CENTER, "%s", tr(S::MenuOpen));
    gfx::text(308, 226, 15, COL_TEXT, CENTER, "%s", tr(S::MenuSettings));
}

void drawTopDaily(const Game& g) {
    drawTopTitle(tr(S::MenuDaily), true);
    const int ymd = todayYmd(), cur = g.save.streakCurrent(ymd), best = g.save.streakBest();
    gfx::text(TOP_W / 2.f, 154, 12, COL_YELLOW, CENTER, tr(cur == 1 ? S::DailyStreak1 : S::DailyStreak), cur);
    gfx::text(TOP_W / 2.f, 174, 12, COL_TEXT, CENTER, tr(best == 1 ? S::DailyBest1 : S::DailyBest), best);
    gfx::text(TOP_W / 2.f, 194, 12, COL_TEXT, CENTER, tr(S::DailyDays), g.save.daysPlayed());
}

void drawTopMenu(const Game& g) {
    const u32 cols[7] = {TITLE_CYCLE[0], TITLE_CYCLE[1], TITLE_CYCLE[2], TITLE_CYCLE[3], COL_TEXT, COL_TEXT, COL_TEXT};
    gfx::titleText(TOP_W / 2.f, 104, 64, "flow3ds", cols, 7);
    gfx::text(TOP_W / 2.f, 148, 24, COL_TEXT, CENTER, "%s", VERSION_TEXT);
    if (g.packs.empty()) gfx::text(TOP_W / 2.f, 184, 16, COL_WARN, CENTER, "%s", tr(S::NoPacks));
    gfx::text(90, 226, 15, COL_TEXT, CENTER, "%s", tr(S::MenuUpDown));
    gfx::text(198, 226, 15, COL_TEXT, CENTER, "%s", tr(S::MenuOpen));
    gfx::text(308, 226, 15, COL_TEXT, CENTER, "%s", tr(S::MenuSettings));
}

void drawBottomMenu(const Game& g) {
    const char* labels[MENU_COUNT] = {tr(S::MenuFreePlay), tr(S::MenuDaily), tr(S::MenuWeekly), tr(S::MenuTimeTrial), tr(S::SetTitle)};
    const int t = (int)(osGetTime() - g.menuAppearStart);
    for (int i = 0; i < MENU_COUNT; ++i) {
        const float a = g.menuStagger ? anim::staggerAlpha(t, i) : 1.f;
        if (a <= 0.f) continue;
        // select option =yellow
        gfx::text(30, MENU_Y[i], MENU_PX[i], gfx::withAlpha(i == g.menuSel ? COL_YELLOW : COL_TEXT, a), LEFT, "%s", labels[i]);
    }
    // remaining daily puzzles info
    const int pending = g.save.dailyRemaining(todayYmd());
    const float a1 = g.menuStagger ? anim::staggerAlpha(t, 1) : 1.f;
    if (pending > 0 && a1 > 0.f) {
        gfx::banner(214, MENU_Y[1] - 8.5f, 31, 17, gfx::withAlpha(rgb(255, 0, 0), a1));
        gfx::text(230, MENU_Y[1], 14, gfx::withAlpha(COL_TEXT, a1), CENTER, "%d", pending);
    }
    // remaining weekly puzzles info
    const int pendingW = g.save.weeklyRemaining(todayWeek());
    const float a2 = g.menuStagger ? anim::staggerAlpha(t, 2) : 1.f;
    if (pendingW > 0 && a2 > 0.f) {
        const float bx = std::max(214.f, 30.f + gfx::textWidth(22, labels[2]) + 12.f);
        gfx::banner(bx, MENU_Y[2] - 8.5f, 31, 17, gfx::withAlpha(rgb(25, 83, 253), a2));
        gfx::text(bx + 16, MENU_Y[2], 14, gfx::withAlpha(COL_TEXT, a2), CENTER, "%d", pendingW);
    }
    const float a3 = g.menuStagger ? anim::staggerAlpha(t, 3) : 1.f;
    if (a3 > 0.f) gfx::stopwatch(230, MENU_Y[3] + 1, 9.f, gfx::withAlpha(COL_TEXT, a3), COL_BG);
}

void drawBottomPacks(const Game& g) {
    drawList(
        g.packList, g.packSel,
        [&](int firstPack) {
            const Pack& p = g.packs[firstPack];
            return HeaderView{p.group, packColor(p), sectionAllPerfect(g, firstPack)};
        },
        [&](int i) {
            const Pack& p = g.packs[i];
            char cnt[24];
            snprintf(cnt, sizeof cnt, "%d/%d", g.save.completed(p.file), (int)p.levels.size());
            return ItemView{p.name, cnt, packColor(p), packAllPerfect(g, p)};
        });
}

void drawBottomTrialMenu(const Game& g) {
    drawList(
        g.ttList, g.ttSel,
        [&](int s) {
            char h[16];
            snprintf(h, sizeof h, "%dx%d", TT_SIZES[s], TT_SIZES[s]);
            return HeaderView{h, trialSizeColor(s), false};
        },
        [&](int id) {
            const int s = ttSizeIdx(id), d = ttDurIdx(id);
            char left[32], right[16] = "";
            const int secs = TT_SECONDS[d];
            if (secs < 60) snprintf(left, sizeof left, tr(S::TtSeconds), secs);
            else if (secs == 60) snprintf(left, sizeof left, "%s", tr(S::TtMinute));
            else snprintf(left, sizeof left, tr(S::TtMinutes), secs / 60);
            const int best = g.save.ttBest(TT_SIZES[s], secs);
            if (best > 0) snprintf(right, sizeof right, "%d", best);
            return ItemView{left, right, trialSizeColor(s), false};
        });
}

void drawLevelButton(float x, float y, u32 border, bool selected, bool done, bool star, const char* label) {
    const float sz = (float)LV_BTN;
    gfx::rect(x, y, Z, sz, sz, rgb(0, 0, 0, 150));
    if (done) gfx::rect(x, y, Z, sz, sz, gfx::withAlpha(border, 0.22f));
    if (star) gfx::star(x + sz / 2, y + sz / 2 + 1, 16.f, rgb(105, 105, 105), 0.5f);
    const u32 frame = selected ? rgb(200, 200, 200) : border;
    gfx::rect(x, y, Z, sz, 2, frame);
    gfx::rect(x, y + sz - 2, Z, sz, 2, frame);
    gfx::rect(x, y + 2, Z, 2, sz - 4, frame);
    gfx::rect(x + sz - 2, y + 2, Z, 2, sz - 4, frame);
    gfx::text(x + sz / 2, y + sz / 2, 17, COL_TEXT, CENTER, "%s", label);
}

u32 sizeBorderColor(int size) { return SIZE_COLORS[(((size - 5) % 5) + 5) % 5]; }

// darkens a color
u32 dimColor(u32 c, float f) {
    return rgb((u8)((c & 0xFF) * f), (u8)(((c >> 8) & 0xFF) * f), (u8)(((c >> 16) & 0xFF) * f), (u8)(c >> 24));
}

void drawBottomDaily(const Game& g) {
    const int ymd = todayYmd(), n = dailyCount(ymd), y0 = dailyY0(n);
    for (int i = 0; i < n; ++i) {
        const float x = (float)(DAILY_BTN_X0 + (i % DAILY_COLS) * LV_CELL_W), y = (float)(y0 + (i / DAILY_COLS) * LV_CELL_H);
        const bool done = g.save.dailyDone(ymd, i);
        char label[16];
        snprintf(label, sizeof label, "%d", i + 1);
        drawLevelButton(x, y, dimColor(sizeBorderColor(dailySize(ymd, i)), done ? 0.6f : 1.f), i == g.dailySel, done, done, label);
    }
}

void drawBottomWeekly(const Game& g) {
    const int week = todayWeek();
    for (int i = 0; i < WEEKLY_COUNT; ++i) {
        const float x = (float)(LV_X0 + (i % LV_COLS) * LV_CELL_W), y = (float)(LV_Y0 + (i / LV_COLS) * LV_CELL_H);
        const bool done = g.save.weeklyDone(week, i);
        char label[16];
        snprintf(label, sizeof label, "%d", i + 1);
        drawLevelButton(x, y, dimColor(sizeBorderColor(weeklySize(week, i)), done ? 0.6f : 1.f), i == g.weeklySel, done, done, label);
    }
}

int weeklyDaysRemaining() {
    const int today = todayYmd();
    return 7 - (dayNumber(today) - dayNumber(weekStart(today)));
}

void drawTopWeekly(const Game& g) {
    drawTopTitle(tr(S::MenuWeekly), true);
    const int cur = g.save.weeklyStreakCurrent(todayWeek()), best = g.save.weeklyStreakBest();
    gfx::text(TOP_W / 2.f, 154, 12, COL_YELLOW, CENTER, tr(cur == 1 ? S::WeeklyStreak1 : S::WeeklyStreak), cur);
    gfx::text(TOP_W / 2.f, 174, 12, COL_TEXT, CENTER, tr(best == 1 ? S::WeeklyBest1 : S::WeeklyBest), best);
    gfx::text(TOP_W / 2.f, 194, 12, COL_TEXT, CENTER, tr(S::WeeklyWeeks), g.save.weeksPlayed());
    const int left = weeklyDaysRemaining();
    char num[16];
    snprintf(num, sizeof num, "%d", left);
    const float xr = TOP_W - 10.f;
    gfx::text(xr, 14, 14, COL_YELLOW, RIGHT, "%s", num);
    gfx::text(xr - gfx::textWidth(14, num) - 6.f, 14, 14, COL_TEXT, RIGHT, "%s", tr(left == 1 ? S::WeeklyDayLeft : S::WeeklyDaysLeft));
}

void drawTopLevels(const Game& g) {
    const Pack& p = curPack(g);
    const int n = (int)p.levels.size();
    const int perPage = lvPerPage(p);
    const int pages = (n + perPage - 1) / perPage;
    const LevelDef& d = p.levels[g.levelSel];
    const LevelDef& pd = p.levels[(g.levelSel / perPage) * perPage];
    const LevelRecord r = g.save.get(p.file, g.levelSel);

    gfx::text(TOP_W / 2.f, 34, 30, packColor(p), CENTER, "%s", p.name.c_str());
    gfx::text(TOP_W / 2.f, 66, 16, COL_DIM, CENTER, tr(S::LvPage), g.levelSel / perPage + 1, pages, pd.w, pd.h);
    gfx::text(TOP_W / 2.f, 86, 16, COL_DIM, CENTER, tr(S::LvTotals), g.save.completed(p.file), n, g.save.stars(p.file), n);

    gfx::text(TOP_W / 2.f, 128, 26, COL_YELLOW, CENTER, tr(S::LvName), g.levelSel + 1);
    gfx::text(TOP_W / 2.f, 154, 16, COL_DIM, CENTER, tr(S::LvInfo), d.w, d.h, (int)d.flows.size());
    gfx::star(TOP_W / 2.f, 186, 12.f, r.perfect ? COL_STAR_ON : COL_STAR_OFF);
    if (r.bestMoves > 0) gfx::text(TOP_W / 2.f, 208, 15, COL_DIM, CENTER, tr(S::LvBest), (int)r.bestMoves);
    gfx::text(TOP_W / 2.f, 228, 14, COL_DIM, CENTER, "%s", tr(S::LvHint));
}

void drawBottomLevels(const Game& g) {
    const Pack& p = curPack(g);
    const int n = (int)p.levels.size();
    const int cols = lvCols(p), perPage = lvPerPage(p), x0 = lvX0(cols);
    const int page = g.levelSel / perPage;
    for (int i = 0; i < perPage; ++i) {
        const int idx = page * perPage + i;
        if (idx >= n) break;
        const float x = (float)(x0 + (i % cols) * LV_CELL_W);
        const float y = (float)(LV_Y0 + (i / cols) * LV_CELL_H);
        const LevelRecord r = g.save.get(p.file, idx);
        char label[16];
        snprintf(label, sizeof label, "%d", idx + 1);
        drawLevelButton(x, y, sizeBorderColor(p.levels[idx].w), idx == g.levelSel, r.completed, r.perfect, label);
    }
}

void drawTopPlay(const Game& g) {
    const Board& b = g.board;
    const bool trial = g.mode == Mode::Trial;
    const bool free = g.mode == Mode::Free;
    const int n = free ? (int)curPack(g).levels.size() : 0;
    const int hints = hintsLeft(g);

    // title: back arrow, mode/level name, and board size
    gfx::icon(gfx::Icon::Back, 19, 18, 13, COL_TEXT, COL_BG);
    gfx::text(19, 38, 12, COL_DIM, CENTER, "B");
    char title[40];
    if (free) snprintf(title, sizeof title, tr(S::PlayLevel), g.levelSel + 1);
    else snprintf(title, sizeof title, "%s", tr(trial ? S::MenuTimeTrial : g.mode == Mode::Weekly ? S::WeeklyPlay : S::DailyPlay));
    gfx::text(40, 18, 23, COL_YELLOW, LEFT, "%s", title);
    gfx::text(40 + gfx::textWidth(23, title) + 8, 19, 17, COL_DIM, LEFT, "%dx%d", b.width(), b.height());

    // time trial: large countdown and solved puzzles
    if (trial && !g.won) {
        char clk[16];
        fmtClock(clk, sizeof clk, g.clock.remainingMs);
        const bool low = g.clock.running && g.clock.remainingMs <= 5000.f;
        const u32 cc = low ? rgb(255, 0, 0) : (g.clock.running ? COL_TEXT : COL_DIM);
        gfx::titleText(TOP_W / 2.f, 98, 64, clk, &cc, 1);
        gfx::text(TOP_W / 2.f, 150, 20, COL_TEXT, CENTER, tr(S::TtSolved), g.ttSolved);
    }

    // row of icons (each with its own button underneath). depends on the mode
    const float iy = 204.f, ly = 228.f;
    gfx::icon(gfx::Icon::Gear, 43, iy, 15, COL_TEXT, COL_BG);
    gfx::text(43, ly, 12, COL_DIM, CENTER, "SELECT");
    if (!trial) {
        gfx::icon(gfx::Icon::Restart, 195, iy, 15, COL_TEXT, COL_BG);
        gfx::text(195, ly, 12, COL_DIM, CENTER, "X");
    }
    if (free) {
        gfx::icon(gfx::Icon::Prev, 140, iy, 15, g.levelSel > 0 ? COL_TEXT : COL_OFF, COL_BG);
        gfx::text(140, ly, 12, COL_DIM, CENTER, "L");
        gfx::icon(gfx::Icon::Next, 250, iy, 15, g.levelSel + 1 < n ? COL_TEXT : COL_OFF, COL_BG);
        gfx::text(250, ly, 12, COL_DIM, CENTER, "R");
    }
    if (!trial) {
        const u32 hintCol = (hints > 0 && b.hasSolution()) ? COL_TEXT : COL_OFF;
        gfx::text(328, iy, 17, hintCol, RIGHT, tr(S::HintCount), hints);
        gfx::icon(gfx::Icon::Hint, 347, iy, 15, hintCol, COL_BG);
        gfx::text(347, ly, 12, COL_DIM, CENTER, "Y");
    }

    // victory
    if (g.won) {
        const float a = anim::resultAlpha((int)(osGetTime() - g.winStart));
        if (a > 0.f) {
            const u8 al = (u8)(a * 255.f);
            const u32 white = rgb(255, 255, 255, al);
            const bool earned = g.dailyEarnedHint || g.weeklyEarnedHint;
            const bool extra = trial || earned;
            gfx::star(TOP_W / 2.f, extra ? 78.f : 98.f, extra ? 32.f : 38.f, g.perfect ? white : rgb(90, 90, 90, al), 0.5f);
            gfx::text(TOP_W / 2.f, extra ? 130.f : 158.f, 24, white, CENTER, "%s", tr(trial ? S::TtTimesUp : S::WinTitle));
            if (trial) {
                gfx::text(TOP_W / 2.f, 158.f, 18, white, CENTER, tr(S::TtResult), g.ttSolved);
                if (g.ttNewRecord) gfx::text(TOP_W / 2.f, 178.f, 15, rgb(255, 238, 0, al), CENTER, "%s", tr(S::TtRecord));
            } else if (earned) {
                gfx::text(TOP_W / 2.f, 160.f, 18, rgb(240, 240, 0, al), CENTER, "%s", tr(g.weeklyEarnedHint ? S::WeeklyEarned : S::DailyEarned));
            }
        }
    }
}

void drawPlayArea(const Board& b, const char* third) {
    char hud[4][48];
    snprintf(hud[0], sizeof hud[0], tr(S::HudFlows), b.connectedCount(), b.numFlows());
    snprintf(hud[1], sizeof hud[1], tr(S::HudMoves), b.moves());
    snprintf(hud[2], sizeof hud[2], "%s", third);
    snprintf(hud[3], sizeof hud[3], tr(S::HudPipe), b.percentFilled());
    float widths[4], sum = 0;
    for (int i = 0; i < 4; ++i) {
        widths[i] = gfx::textWidth(12, hud[i]);
        sum += widths[i];
    }
    const float gap = std::max(4.f, (288.f - sum) / 3.f);
    float x = 16.f;
    const bool overMoves = b.moves() > b.numFlows();
    for (int i = 0; i < 4; ++i) {
        const u32 col = (i == 1 && overMoves) ? rgb(255, 127, 0) : COL_TEXT;
        gfx::text(x, 10, 12, col, LEFT, "%s", hud[i]);
        x += widths[i] + gap;
    }
    drawBoard(b, boardLayout(b));
}

void hudThird(const Game& g, char* out, size_t n) {
    if (g.mode == Mode::Trial) {
        snprintf(out, n, tr(S::TtSolved), g.ttSolved);
    } else if (g.mode == Mode::Free) {
        const LevelRecord rec = g.save.get(curPack(g).file, g.levelSel);
        char best[16];
        if (rec.bestMoves > 0) snprintf(best, sizeof best, "%d", (int)rec.bestMoves);
        else snprintf(best, sizeof best, "-");
        snprintf(out, n, tr(S::HudBest), best);
    } else {
        snprintf(out, n, tr(S::HudBest), "-");
    }
}

void drawBottomPlay(const Game& g) {
    char third[48];
    hudThird(g, third, sizeof third);
    g_gridColor = g.mode == Mode::Free   ? gridColorForPack(curPack(g))
                : g.mode == Mode::Daily  ? GRID_RED
                : g.mode == Mode::Weekly ? GRID_BLUE
                                         : GRID_GREEN;

    if (g.flipping) {
        const int t = (int)(osGetTime() - g.flipStart);
        C2D_ViewReset();
        C2D_ViewTranslate(BOT_W / 2.f, SCR_H / 2.f);
        C2D_ViewScale(std::max(0.02f, anim::flipScaleX(t)), 1.f);
        C2D_ViewTranslate(-BOT_W / 2.f, -SCR_H / 2.f);
        drawPlayArea(anim::flipShowsNew(t) ? g.board : g.flipFrom, third);
        C2D_ViewReset();
        return;
    }

    drawPlayArea(g.board, third);

    if (g.won) {
        const float dim = anim::resultAlpha((int)(osGetTime() - g.winStart));
        if (dim > 0.f) gfx::rect(0, 0, Z, BOT_W, SCR_H, rgb(0, 0, 0, (u8)(dim * 110.f)));
        const float a = anim::boardStarAlpha((int)(osGetTime() - g.winStart));
        if (a > 0.f) {
            const Layout L = boardLayout(g.board);
            gfx::star(L.ox + L.cell * g.board.width() / 2.f, L.oy + L.cell * g.board.height() / 2.f,
                      L.cell * g.board.width() * 0.43f, rgb(255, 255, 255, (u8)(a * 255.f)), 0.5f);
        }
    }
}

void drawBottomSettings(const Game& g) {
    const AudioInfo& a = audio::info();
    const bool soundOk = a.status == AudioStatus::Ok;
    const char* labels[SET_ROWS] = {tr(S::SetSound), tr(S::SetLanguage), tr(S::SetColors), tr(S::SetLabels), tr(S::SetBackground)};
    const char* values[SET_ROWS];
    values[0] = !soundOk ? tr(S::SetUnavailable) : g.settings.sound ? tr(S::SetOn) : tr(S::SetOff);
    values[1] = g.settings.language == 0 ? "English" : "Español";
    static constexpr S kPaletteKeys[PALETTE_COUNT] = {
        S::SetPalette0, S::SetPalette1, S::SetPalette2, S::SetPalette3,
        S::SetPalette4, S::SetPalette5, S::SetPalette6, S::SetPalette7,
        S::SetPalette8, S::SetPalette9
    };
    values[2] = tr(kPaletteKeys[g.settings.palette]);
    values[3] = g.settings.labels ? tr(S::SetOn) : tr(S::SetOff);
    values[4] = g.settings.bg ? tr(S::SetOn) : tr(S::SetOff);

    for (int i = 0; i < SET_ROWS; ++i) {
        const float y = (float)(SET_Y0 + i * SET_ROW_H);
        if (i == g.settingsSel) gfx::rect(0, y, Z, BOT_W, SET_ROW_H - 6, rgb(255, 255, 255, 30));
        gfx::text(22, y + (SET_ROW_H - 6) / 2.f, 21, COL_TEXT, LEFT, "%s", labels[i]);
        gfx::text(298, y + (SET_ROW_H - 6) / 2.f, 21, (i == 0 && !soundOk) ? COL_OFF : COL_TEXT, RIGHT, "%s", values[i]);
    }

    // no audio warning
    const float wy = SET_Y0 + SET_ROWS * SET_ROW_H + 12.f;
    if (a.status == AudioStatus::NoFirmware) gfx::text(BOT_W / 2.f, wy, 14, COL_WARN, CENTER, "%s", tr(S::SndNoFirm));
    else if (a.status == AudioStatus::InitFailed) gfx::text(BOT_W / 2.f, wy, 14, COL_WARN, CENTER, tr(S::SndFail), a.result);
    else if (a.status == AudioStatus::Ok && a.loaded < a.total)
        gfx::text(BOT_W / 2.f, wy, 14, COL_WARN, CENTER, tr(S::SndPartial), a.loaded, a.total);
}

void drawTop(const Game& g) {
    switch (g.screen) {
        case Screen::Menu: drawTopMenu(g); break;
        case Screen::Packs: drawTopTitle(tr(S::TitleLevels), true); break;
        case Screen::Levels: drawTopLevels(g); break;
        case Screen::Play: drawTopPlay(g); break;
        case Screen::Settings: drawTopTitle(tr(S::SetTitle), true); break;
        case Screen::TimeTrial: drawTopTitle(tr(S::MenuTimeTrial), true); break;
        case Screen::Daily: drawTopDaily(g); break;
        case Screen::Weekly: drawTopWeekly(g); break;
    }
}

void drawBottom(const Game& g) {
    switch (g.screen) {
        case Screen::Menu: drawBottomMenu(g); break;
        case Screen::Packs: drawBottomPacks(g); break;
        case Screen::Levels: drawBottomLevels(g); break;
        case Screen::Play: drawBottomPlay(g); break;
        case Screen::Settings: drawBottomSettings(g); break;
        case Screen::TimeTrial: drawBottomTrialMenu(g); break;
        case Screen::Daily: drawBottomDaily(g); break;
        case Screen::Weekly: drawBottomWeekly(g); break;
    }
}

void stepGame(Game& g, u32 kDown, u32 kHeld, u32 kUp, const touchPosition& touch, u64 now) {
    g.dtMs = std::min(250.f, (float)(now - g.lastMs));  
    g.lastMs = now;
    g.save.dailySync(todayYmd());  
    if (BG_ENABLED && g.settings.bg && !(BG_PAUSE_WHILE_PLAYING && g.screen == Screen::Play))
        bg::update(std::min(g.dtMs, 50.f) / 1000.f);
    if (g.menuStagger && (int)(now - g.menuAppearStart) > anim::staggerTotalMs(MENU_COUNT)) g.menuStagger = false;

    switch (g.screen) {
        case Screen::Menu: updateMenu(g, kDown, touch); break;
        case Screen::Packs: updatePacks(g, kDown, touch); break;
        case Screen::Levels: updateLevels(g, kDown, touch); break;
        case Screen::Play: updatePlay(g, kDown, kHeld, kUp, touch); break;
        case Screen::Settings: updateSettings(g, kDown, touch); break;
        case Screen::TimeTrial: updateTrialMenu(g, kDown, touch); break;
        case Screen::Daily: updateDailyMenu(g, kDown, touch); break;
        case Screen::Weekly: updateWeeklyMenu(g, kDown, touch); break;
    }
}

void renderFrame(const Game& g, C3D_RenderTarget* top, C3D_RenderTarget* bot) {
    const float fade = anim::pageFade((int)(osGetTime() - g.fadeStart));
    const bool menuChain = g.screen == Screen::Menu && g.menuStagger;  

    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    gfx::beginFrame();

    C2D_TargetClear(top, COL_BG);
    C2D_SceneBegin(top);
    if (BG_ENABLED && g.settings.bg) bg::draw(false);
    gfx::setFade(fade);
    drawTop(g);
    gfx::setFade(1.f);

    C2D_TargetClear(bot, COL_BG);
    C2D_SceneBegin(bot);
    if (BG_ENABLED && g.settings.bg) bg::draw(true);
    gfx::setFade(menuChain ? 1.f : fade);
    drawBottom(g);
    gfx::setFade(1.f);

    C3D_FrameEnd(0);
}

}  // namespace

int main(int, char**) {
    romfsInit();
    cfguInit();
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    gfx::init();
    bg::init(osGetTime());

    mkdir(SAVE_ROOT, 0777);
    mkdir(SAVE_DIR, 0777);
    audio::init();

    Game g;
    g.settings.load(SETTINGS_FILE);
    applySettings(g);
    loadPacks("romfs:/packs", g.packs);
    g.save.load(SAVE_FILE);
    buildPackList(g);
    buildTrialList(g);
    g.ttSel = ttRowId(0, 0);
    g.dailySel = 0;
    g.fadeStart = g.menuAppearStart = g.lastMs = osGetTime();

    while (aptMainLoop()) {
        hidScanInput();
        const u32 kDown = hidKeysDown(), kHeld = hidKeysHeld(), kUp = hidKeysUp();
        touchPosition touch;
        hidTouchRead(&touch);

        if (kDown & KEY_START) break;

        stepGame(g, kDown, kHeld, kUp, touch, osGetTime());
        renderFrame(g, top, bot);
    }

    gfx::shutdown();
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    audio::shutdown();
    cfguExit();
    romfsExit();
    return 0;
}
