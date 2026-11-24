// PC test of the game logic.
//   g++ -std=c++17 -Wall -Wextra -Isource source/board.cpp source/levels.cpp
//   source/save.cpp source/settings.cpp source/wav.cpp source/texts.cpp source/gen.cpp source/listmenu.cpp source/bgsim.cpp tools/test_board.cpp -o /tmp/test_board && /tmp/test_board
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>
#include <string>

#include "../source/anim.h"
#include "../source/bgsim.h"
#include "../source/board.h"
#include "../source/gen.h"
#include "../source/listmenu.h"
#include "../source/modes.h"
#include "../source/levels.h"
#include "../source/save.h"
#include "../source/settings.h"
#include "../source/texts.h"
#include "../source/wav.h"

static int g_fail = 0, g_checks = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        ++g_checks;                                                          \
        if (!(cond)) {                                                       \
            ++g_fail;                                                        \
            printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #cond);          \
        }                                                                    \
    } while (0)

static LevelDef make3x3() {
    LevelDef d;
    d.w = d.h = 3;
    d.flows.push_back({{0, 0}, {2, 0}});
    d.flows.push_back({{0, 2}, {2, 2}});
    return d;
}

static void testRules() {
    Board b;
    b.load(make3x3());

    CHECK(b.beginStroke(0, 0));
    b.dragTo(2, 0);  
    CHECK(b.flowComplete(0));
    CHECK(b.path(0).size() == 3);
    b.dragTo(2, 1);  
    CHECK(b.path(0).size() == 3);
    b.dragTo(1, 0);  
    CHECK(b.path(0).size() == 2);
    CHECK(b.ownerAt(2, 0) == -1);
    b.dragTo(2, 0);
    CHECK(b.flowComplete(0));
    b.endStroke();
    CHECK(b.moves() == 1);

    CHECK(b.beginStroke(0, 2));
    b.dragTo(0, 1);
    b.dragTo(1, 1);
    b.dragTo(1, 0);
    CHECK(b.ownerAt(1, 0) == 1);
    CHECK(b.path(0).size() == 1); 
    CHECK(b.ownerAt(2, 0) == -1);
    CHECK(!b.flowComplete(0));
    b.endStroke();
    CHECK(b.moves() == 2);

    CHECK(b.beginStroke(1, 0));  
    b.dragTo(0, 0);              
    CHECK(b.ownerAt(0, 0) == 0);
    CHECK(b.path(1).back().x == 1 && b.path(1).back().y == 0);
    b.endStroke();

    CHECK(b.beginStroke(1, 1));
    CHECK(b.path(1).size() == 3);
    CHECK(b.ownerAt(1, 0) == -1);
    b.endStroke();

    CHECK(b.beginStroke(0, 2));
    CHECK(b.path(1).size() == 1);
    CHECK(b.ownerAt(0, 1) == -1);
    b.endStroke();

    CHECK(!b.beginStroke(2, 1));
    CHECK(!b.strokeActive());

    b.beginStroke(0, 2);
    b.dragTo(0, 1);
    b.dragTo(1, 1);
    b.dragTo(1, 2);
    b.dragTo(0, 2);  
    CHECK(b.path(1).size() == 1);
    b.endStroke();
}

static void testPack(const Pack& pack) {
    int solvedCount = 0, withSolution = 0;
    for (size_t li = 0; li < pack.levels.size(); ++li) {
        const LevelDef& def = pack.levels[li];
        Board b;
        b.load(def);
        bool ok = b.hasSolution();
        withSolution += ok ? 1 : 0;
        for (const auto& path : def.solution) {
            ok &= b.beginStroke(path[0].x, path[0].y);
            for (size_t i = 1; i < path.size(); ++i) b.dragTo(path[i].x, path[i].y);
            b.endStroke();
        }
        if (ok && b.solved() && b.moves() == b.numFlows() && isPerfect(b.moves(), b.numFlows())) ++solvedCount;
        else printf("  nivel %zu de %s NO se resolvió\n", li, pack.file.c_str());
    }
    CHECK(withSolution == (int)pack.levels.size());
    CHECK(solvedCount == (int)pack.levels.size());

    int hintSolved = 0;
    for (size_t li = 0; li < pack.levels.size(); li += 7) {
        Board b;
        b.load(pack.levels[li]);
        int uses = 0;
        while (!b.solved() && uses < 40 && b.applyHint()) ++uses;
        if (b.solved() && uses == b.numFlows() && b.moves() == b.numFlows()) ++hintSolved;
        else printf("  pistas: nivel %zu de %s no quedó resuelto (usos=%d)\n", li, pack.file.c_str(), uses);
    }
    CHECK(hintSolved == (int)((pack.levels.size() + 6) / 7));

    printf("%-20s %-14s %-7s %3d/%3zu niveles resueltos con su solución\n", pack.file.c_str(), pack.name.c_str(),
           pack.group.c_str(), solvedCount, pack.levels.size());
}

static void testStructure(const std::vector<Pack>& packs) {
    CHECK(packs.size() == 7);
    for (const Pack& p : packs) {
        const bool intro = (p.name == "Classic Pack" || p.name == "Bonus Pack");
        CHECK(p.group == (intro ? "Intro" : "Manias"));
        CHECK(intro ? (p.g > p.r && p.g > p.b) : (p.r > p.g && p.r > p.b));  // verde / rojo
    }
    for (const Pack& p : packs) {
        CHECK(p.levels.size() == 150);
        if (p.name == "Classic Pack" || p.name == "Bonus Pack") {
            for (size_t i = 0; i < p.levels.size(); ++i) CHECK(p.levels[i].w == 5 + (int)(i / 30));
        } else {
            int n = atoi(p.name.c_str());
            for (const LevelDef& d : p.levels) CHECK(d.w == n && d.h == n);
        }
    }
}

static void testPopDistribution() {
    auto counts = [](int flows) {
        std::vector<int> c(4, 0);
        int prev = 0;
        for (int s = 0; s < flows; ++s) {
            int i = popIndexForStreak(s, flows);
            CHECK(i >= 0 && i <= 3);
            CHECK(i >= prev);
            prev = i;
            c[i]++;
        }
        return c;
    };
    auto eq = [](std::vector<int> a, std::vector<int> b) { return a == b; };
    CHECK(eq(counts(6), {2, 1, 1, 2})); 
    CHECK(eq(counts(4), {1, 1, 1, 1}));
    CHECK(eq(counts(8), {2, 2, 2, 2}));
    CHECK(eq(counts(10), {3, 2, 2, 3}));
    for (int n = 4; n <= 16; ++n) {
        auto c = counts(n);
        CHECK(c[0] > 0 && c[1] > 0 && c[2] > 0 && c[3] > 0);
    }
    CHECK(popIndexForStreak(0, 1) == 0);
    CHECK(popIndexForStreak(0, 2) == 0 && popIndexForStreak(1, 2) == 3);
    CHECK(popIndexForStreak(99, 6) == 3); 
}

static int countEv(const std::vector<BoardEvent>& v, BoardEvent e) {
    int n = 0;
    for (auto x : v) n += (x == e);
    return n;
}

static void testEvents() {
    Board b;
    b.load(make3x3());
    b.beginStroke(0, 0);
    b.dragTo(2, 0);
    auto ev = b.takeEvents();
    CHECK(countEv(ev, BoardEvent::Connected) == 1);
    CHECK(b.takeEvents().empty());
    b.endStroke();
    b.beginStroke(0, 0);
    ev = b.takeEvents();
    CHECK(countEv(ev, BoardEvent::Broken) == 1);
    b.endStroke();
    b.beginStroke(0, 0);
    b.dragTo(2, 0);
    b.endStroke();
    b.takeEvents();
    b.beginStroke(0, 2);
    b.dragTo(0, 1);
    b.dragTo(1, 1);
    CHECK(b.takeEvents().empty());
    b.dragTo(1, 0);
    ev = b.takeEvents();
    CHECK(countEv(ev, BoardEvent::CutOther) == 1);
    CHECK(countEv(ev, BoardEvent::Broken) == 1);
    CHECK(countEv(ev, BoardEvent::Connected) == 0);
    b.endStroke();
    b.reset();
    b.beginStroke(0, 0);
    b.dragTo(1, 0);
    b.endStroke();
    b.takeEvents();
    b.beginStroke(0, 2);
    b.dragTo(0, 1);
    b.dragTo(1, 1);
    b.dragTo(1, 0);
    ev = b.takeEvents();
    CHECK(countEv(ev, BoardEvent::CutOther) == 1);
    CHECK(countEv(ev, BoardEvent::Broken) == 0);
}

static void testWavFiles() {
    const char* names[] = {"select", "pop1", "pop2", "pop3", "pop4", "winrst"};
    for (const char* n : names) {
        std::string path = std::string("romfs/sounds/") + n + ".wav";
        FILE* f = fopen(path.c_str(), "rb");
        CHECK(f != nullptr);
        if (!f) continue;
        std::vector<uint8_t> buf;
        uint8_t tmp[4096];
        size_t got;
        while ((got = fread(tmp, 1, sizeof tmp, f)) > 0) buf.insert(buf.end(), tmp, tmp + got);
        fclose(f);
        WavInfo wi;
        CHECK(parseWav(buf.data(), buf.size(), wi));
        CHECK(wi.channels == 1 && wi.bits == 16 && wi.rate == 44100);
        CHECK(wi.pcmBytes > 1000 && wi.pcmBytes % 2 == 0);
    }
    uint8_t junk[16] = {0};
    WavInfo wi;
    CHECK(!parseWav(junk, sizeof junk, wi));
}

static std::string convs(const char* s) {
    std::string out;
    for (; *s; ++s) {
        if (*s != '%') continue;
        ++s;
        if (*s == '%') continue;
        while (*s && !strchr("diuxXsc", *s)) ++s;
        if (!*s) break;
        out += *s;
    }
    return out;
}

static void testStrings() {
    for (int i = 0; i < (int)S::Count; ++i) {
        const char* en = trLang((S)i, Lang::EN);
        const char* es = trLang((S)i, Lang::ES);
        CHECK(en && es && *en && *es);
        CHECK(convs(en) == convs(es));
    }
    CHECK(language() == Lang::EN);
    setLanguage(Lang::ES);
    CHECK(std::string(tr(S::WinTitle)) == "¡Nivel completado!");
    setLanguage(Lang::EN);
    CHECK(std::string(tr(S::WinTitle)) == "Level complete!");
}

static void testAnimations() {
    using namespace anim;
    const float mx = STAR_MAX_ALPHA;
    CHECK(boardStarAlpha(0) == 0.f && boardStarAlpha(-5) == 0.f);
    CHECK(std::fabs(boardStarAlpha(STAR_IN_MS / 2) - mx / 2) < 0.01f);               
    CHECK(std::fabs(boardStarAlpha(STAR_IN_MS) - mx) < 1e-5f);                        
    CHECK(std::fabs(boardStarAlpha(STAR_IN_MS + STAR_HOLD_MS / 2) - mx) < 1e-5f);     
    CHECK(std::fabs(boardStarAlpha(STAR_IN_MS + STAR_HOLD_MS + STAR_OUT_MS / 2) - mx / 2) < 0.01f);  
    CHECK(boardStarAlpha(STAR_TOTAL_MS) == 0.f && boardStarAlpha(STAR_TOTAL_MS + 500) == 0.f);
    float prev = 0.f;
    bool rising = true, ok = true;
    for (int t = 0; t <= STAR_TOTAL_MS; ++t) {  
        const float a = boardStarAlpha(t);
        ok &= (a >= 0.f && a <= mx + 1e-5f);
        if (rising && a < prev - 1e-6f) rising = false;
        else if (!rising && a > prev + 1e-6f) ok = false;
        prev = a;
    }
    CHECK(ok);
    CHECK(resultAlpha(0) == 0.f && resultAlpha(STAR_TOTAL_MS) == 0.f);
    CHECK(resultAlpha(STAR_TOTAL_MS + RESULT_FADE_MS / 2) > 0.4f && resultAlpha(STAR_TOTAL_MS + RESULT_FADE_MS / 2) < 0.6f);
    CHECK(resultAlpha(STAR_TOTAL_MS + RESULT_FADE_MS) == 1.f && resultAlpha(100000) == 1.f);
    CHECK(flipScaleX(0) == 1.f && flipScaleX(FLIP_MS) == 1.f && flipScaleX(FLIP_MS + 100) == 1.f);
    CHECK(flipScaleX(FLIP_MS / 2) < 0.02f);
    CHECK(std::fabs(flipScaleX(FLIP_MS / 4) - 0.7071f) < 0.02f);
    CHECK(std::fabs(flipScaleX(FLIP_MS / 4) - flipScaleX(FLIP_MS - FLIP_MS / 4)) < 0.02f); 
    CHECK(flipScaleX(1) > 0.99f && flipScaleX(FLIP_MS - 1) > 0.99f);
    CHECK(!flipShowsNew(FLIP_MS / 2 - 1) && flipShowsNew(FLIP_MS / 2));
    CHECK(!flipDone(FLIP_MS - 1) && flipDone(FLIP_MS));
}

static void testFonts() {
    struct F { const char* file; int em; } fonts[] = {{"roboto16", 16}, {"roboto30", 30}, {"roboto64", 64}};
    for (const F& f : fonts) {
        std::string path = std::string("romfs/fonts/") + f.file + ".bcfnt";
        FILE* fp = fopen(path.c_str(), "rb");
        CHECK(fp != nullptr);
        if (!fp) continue;
        unsigned char d[96] = {0};
        size_t got = fread(d, 1, sizeof d, fp);
        fclose(fp);
        CHECK(got == sizeof d && memcmp(d, "CFNT", 4) == 0 && memcmp(d + 20, "FINF", 4) == 0);
        const unsigned tglp = d[20 + 0x10] | (d[20 + 0x11] << 8) | (d[20 + 0x12] << 16) | ((unsigned)d[20 + 0x13] << 24);
        CHECK(tglp + 2 < sizeof d);
        const int cellH = d[tglp + 1];
        const double ratio = (double)cellH / f.em;
        CHECK(ratio > 1.30 && ratio < 1.40); 
    }
}

static void testGenerator() {
    for (int size = 5; size <= 10; ++size) {
        int ok = 0, total = 120;
        for (int seed = 1; seed <= total; ++seed) {
            LevelDef d, d2;
            CHECK(generateLevel(size, (uint64_t)seed, d));
            CHECK(generateLevel(size, (uint64_t)seed, d2));
            bool same = d.flows.size() == d2.flows.size() && d.solution.size() == d2.solution.size();
            for (size_t i = 0; same && i < d.flows.size(); ++i) same = d.flows[i].a == d2.flows[i].a && d.flows[i].b == d2.flows[i].b;
            CHECK(same);  
            const int k = (int)d.flows.size();
            CHECK(d.w == size && d.h == size && (k == size - 1 || k == size));
            int cells = 0;
            bool adjacent = false;
            for (size_t i = 0; i < d.flows.size(); ++i) {
                cells += (int)d.solution[i].size();
                adjacent |= std::abs(d.flows[i].a.x - d.flows[i].b.x) + std::abs(d.flows[i].a.y - d.flows[i].b.y) == 1;
            }
            CHECK(cells == size * size && !adjacent);
            Board b;
            b.load(d);
            bool good = b.hasSolution();
            for (const auto& path : d.solution) {
                good &= b.beginStroke(path[0].x, path[0].y);
                for (size_t i = 1; i < path.size(); ++i) b.dragTo(path[i].x, path[i].y);
                b.endStroke();
            }
            if (good && b.solved() && b.moves() == k) ++ok;
        }
        CHECK(ok == total);
    }
    int distinct = 0;
    LevelDef prev;
    generateLevel(6, 1, prev);
    for (int seed = 2; seed <= 60; ++seed) {
        LevelDef d;
        generateLevel(6, (uint64_t)seed, d);
        bool eq = d.flows.size() == prev.flows.size();
        for (size_t i = 0; eq && i < d.flows.size(); ++i) eq = d.flows[i].a == prev.flows[i].a && d.flows[i].b == prev.flows[i].b;
        distinct += eq ? 0 : 1;
        prev = d;
    }
    CHECK(distinct >= 57);
    LevelDef bad;
    CHECK(!generateLevel(2, 1, bad) && !generateLevel(40, 1, bad));
    LevelDef g8;
    generateLevel(8, 99, g8);
    Board hb;
    hb.load(g8);
    int uses = 0;
    while (!hb.solved() && uses < 20 && hb.applyHint()) ++uses;
    CHECK(hb.solved() && uses == hb.numFlows());

    for (int idx = 0; idx < DAILY_COUNT; ++idx) {
        LevelDef a = dailyLevel(20261107, idx), b2 = dailyLevel(20261107, idx), c = dailyLevel(20261108, idx);
        const int sz = dailySize(20261107, idx);
        CHECK(sz >= 5 && sz <= 8 && a.w == sz && a.h == sz && !a.solution.empty());
        CHECK(dailySize(20261107, idx) == sz);  // estable
        bool same = a.flows.size() == b2.flows.size(), diff = a.w != c.w || a.flows.size() != c.flows.size();
        for (size_t i = 0; same && i < a.flows.size(); ++i) same = a.flows[i].a == b2.flows[i].a && a.flows[i].b == b2.flows[i].b;
        for (size_t i = 0; !diff && i < a.flows.size(); ++i) diff = !(a.flows[i].a == c.flows[i].a && a.flows[i].b == c.flows[i].b);
        CHECK(same);
        CHECK(diff);
    }
    {   
        int count[9] = {0};
        bool allSolvable = true;
        for (int day = 0; day < 60; ++day)
            for (int idx = 0; idx < DAILY_COUNT; ++idx) {
                const int ymd = 20260101 + day;
                const int sz = dailySize(ymd, idx);
                CHECK(sz >= 5 && sz <= 8);
                ++count[sz];
                if (day < 10) {  
                    LevelDef d = dailyLevel(ymd, idx);
                    Board b;
                    b.load(d);
                    for (const auto& path : d.solution) {
                        b.beginStroke(path[0].x, path[0].y);
                        for (size_t i = 1; i < path.size(); ++i) b.dragTo(path[i].x, path[i].y);
                        b.endStroke();
                    }
                    allSolvable &= b.solved() && d.w == sz;
                }
            }
        CHECK(allSolvable);
        for (int sz = 5; sz <= 8; ++sz) CHECK(count[sz] >= 60 && count[sz] <= 180);  
        bool someRepeat = false;
        for (int day = 0; day < 60 && !someRepeat; ++day)
            for (int i = 0; i < DAILY_COUNT; ++i)
                for (int j = i + 1; j < DAILY_COUNT; ++j)
                    someRepeat |= dailySize(20260101 + day, i) == dailySize(20260101 + day, j);
        CHECK(someRepeat);
    }
    {
        bool distinct = true, stable = true, bright = true;
        for (int day = 0; day < 100; ++day) {
            const int ymd = 20260101 + day;
            Rgb8 c[DAILY_COUNT];
            for (int i = 0; i < DAILY_COUNT; ++i) {
                c[i] = dailyColor(ymd, i);
                const Rgb8 again = dailyColor(ymd, i);
                stable &= c[i].r == again.r && c[i].g == again.g && c[i].b == again.b;
                bright &= (c[i].r + c[i].g + c[i].b) > 150;  
                bright &= std::max(c[i].r, std::max(c[i].g, c[i].b)) > 150;  
            }
            for (int i = 0; i < DAILY_COUNT; ++i)
                for (int j = i + 1; j < DAILY_COUNT; ++j) {
                    const int dist = std::abs(c[i].r - c[j].r) + std::abs(c[i].g - c[j].g) + std::abs(c[i].b - c[j].b);
                    distinct &= dist > 90;
                }
        }
        CHECK(stable);
        CHECK(distinct);
        CHECK(bright);
        Rgb8 a = dailyColor(20261107, 0), b = dailyColor(20261108, 0);
        CHECK(a.r != b.r || a.g != b.g || a.b != b.b);  
    }

    CHECK(ymdFromEpoch(0) == 19700101);
    CHECK(ymdFromEpoch(1700000000LL) == 20231114);
    CHECK(ymdFromEpoch(1767225600LL) == 20260101);
    CHECK(ymdFromEpoch(1767225599LL) == 20251231);
}

static void testListMenu() {
    ListMenu m;
    m.addHeader(100);
    m.addItem(0);
    m.addItem(1);
    m.addHeader(101);  
    m.addItem(2);
    const auto& r = m.rows();
    CHECK(r.size() == 5 && r[0].header && !r[1].header);
    CHECK(r[0].y == ListMenu::TOP);
    CHECK(std::fabs(r[1].y - (ListMenu::TOP + ListMenu::HEADER_H + ListMenu::HEADER_PAD)) < 1e-3f);
    CHECK(std::fabs(r[2].y - r[1].y - ListMenu::ITEM_H) < 1e-3f);
    CHECK(std::fabs(r[3].y - (r[2].y + ListMenu::ITEM_H + ListMenu::SECTION_GAP)) < 1e-3f);
    CHECK(m.hasItem(2) && !m.hasItem(100) && m.firstItem() == 0);

    CHECK(m.step(0, +1) == 1 && m.step(1, +1) == 2 && m.step(2, +1) == 0);
    CHECK(m.step(0, -1) == 2 && m.step(2, -1) == 1);

    CHECK(m.itemAt(r[1].y + 3) == 0 && m.itemAt(r[2].y + 3) == 1 && m.itemAt(r[0].y + 3) == -1 && m.itemAt(239) == -1);

    ListMenu t;
    for (int s = 0; s < TT_SIZE_COUNT; ++s) {
        t.addHeader(s);
        for (int d = 0; d < TT_DURATION_COUNT; ++d) t.addItem(ttRowId(s, d));
    }
    CHECK(t.contentHeight() > ListMenu::VIEW_H);
    CHECK(t.scroll() == 0.f);
    bool visible = true;
    for (int s = 0; s < TT_SIZE_COUNT; ++s)
        for (int d = 0; d < TT_DURATION_COUNT; ++d) {
            t.ensureVisible(ttRowId(s, d));
            float y = 0;
            for (const ListRow& row : t.rows()) if (!row.header && row.id == ttRowId(s, d)) y = row.y;
            visible &= (y - t.scroll() >= 0.f && y - t.scroll() + ListMenu::ITEM_H <= ListMenu::VIEW_H);
            visible &= (t.scroll() >= 0.f && t.scroll() <= t.contentHeight() - ListMenu::VIEW_H + 1e-3f);
        }
    CHECK(visible);
    t.ensureVisible(ttRowId(0, 0));
    CHECK(t.scroll() == 0.f); 
    CHECK(ttSizeIdx(ttRowId(2, 3)) == 2 && ttDurIdx(ttRowId(2, 3)) == 3);
}

static void testModesAndFades() {
    TrialClock c;
    c.reset(30);
    CHECK(c.remainingMs == 30000.f && !c.running && !c.over);
    c.tick(5000.f);
    CHECK(c.remainingMs == 30000.f); 
    c.start();
    c.tick(1000.f);
    CHECK(std::fabs(c.remainingMs - 29000.f) < 1e-3f && c.running);
    c.tick(40000.f);
    CHECK(c.over && !c.running && c.remainingMs == 0.f);
    c.start();
    CHECK(!c.running);
    char buf[16];
    fmtClock(buf, sizeof buf, 30000.f); CHECK(std::string(buf) == "0:30");
    fmtClock(buf, sizeof buf, 29001.f); CHECK(std::string(buf) == "0:30"); 
    fmtClock(buf, sizeof buf, 29000.f); CHECK(std::string(buf) == "0:29");
    fmtClock(buf, sizeof buf, 125000.f); CHECK(std::string(buf) == "2:05");
    fmtClock(buf, sizeof buf, 240000.f); CHECK(std::string(buf) == "4:00");
    fmtClock(buf, sizeof buf, 0.f); CHECK(std::string(buf) == "0:00");
    fmtClock(buf, sizeof buf, -50.f); CHECK(std::string(buf) == "0:00");

    using namespace anim;
    CHECK(pageFade(0) == 0.f && pageFade(-10) == 0.f && pageFade(PAGE_FADE_MS) == 1.f && pageFade(99999) == 1.f);
    CHECK(std::fabs(pageFade(PAGE_FADE_MS / 2) - 0.5f) < 0.01f);
    bool mono = true;
    for (int t = 1; t <= PAGE_FADE_MS; ++t) mono &= pageFade(t) >= pageFade(t - 1);
    CHECK(mono);
    CHECK(staggerAlpha(0, 0) == 0.f);
    CHECK(staggerAlpha(STAGGER_FADE_MS, 0) == 1.f);
    CHECK(staggerAlpha(STAGGER_STEP_MS, 1) == 0.f && staggerAlpha(STAGGER_STEP_MS + 10, 1) > 0.f);
    for (int i = 0; i < 3; ++i)
        for (int t = 0; t < 1200; t += 25) CHECK(staggerAlpha(t, i) >= staggerAlpha(t, i + 1)); 
    CHECK(staggerAlpha(staggerTotalMs(4), 3) == 1.f && staggerAlpha(staggerTotalMs(4) - 1, 3) < 1.f);
}

static void testDailyAndTrialSave() {
    SaveData s;
    const int day = 20261107;
    s.dailySync(day);
    CHECK(s.dailyRemaining(day) == DAILY_COUNT && !s.dailyDone(day, 0));
    CHECK(!s.dailyComplete(day, 0));       // el primero: sin pista todavía
    CHECK(s.dailyDone(day, 0) && s.dailyRemaining(day) == DAILY_COUNT - 1);
    CHECK(!s.dailyComplete(day, 0));       // repetir uno ya hecho no hace nada
    for (int i = 1; i < DAILY_COUNT - 1; ++i) CHECK(!s.dailyComplete(day, i));
    CHECK(s.hintsAvailable(0) == 0);
    CHECK(s.dailyComplete(day, DAILY_COUNT - 1));  // el último regala una pista
    CHECK(s.dailyRemaining(day) == 0 && s.hintsAvailable(0) == 1 && s.hintsAvailable(6) == 2);  // 6 estrellas = 1 pista
    CHECK(!s.dailyComplete(day, 1));       // y solo una vez por día
    CHECK(s.hintsAvailable(0) == 1);

    s.ttUpdate(5, 30, 7);
    CHECK(s.save("/tmp/ff_save_daily.txt"));
    SaveData s2;
    s2.load("/tmp/ff_save_daily.txt");
    CHECK(s2.dailyRemaining(day) == 0 && s2.hintsAvailable(0) == 1 && s2.ttBest(5, 30) == 7);

    s2.dailySync(day + 1);
    CHECK(s2.dailyRemaining(day + 1) == DAILY_COUNT && s2.hintsAvailable(0) == 1);
    CHECK(s2.dailyRemaining(day) == DAILY_COUNT); 

    SaveData t;
    CHECK(t.ttBest(6, 60) == 0);
    CHECK(!t.ttUpdate(6, 60, 0));
    CHECK(t.ttUpdate(6, 60, 5) && t.ttBest(6, 60) == 5);
    CHECK(!t.ttUpdate(6, 60, 5) && !t.ttUpdate(6, 60, 3) && t.ttBest(6, 60) == 5); 
    CHECK(t.ttUpdate(6, 60, 9) && t.ttBest(6, 60) == 9);
    CHECK(t.ttBest(6, 120) == 0 && t.ttBest(7, 60) == 0);
}

static int bgVisible(const bgsim::Sim& s, bool bottom) {
    using namespace bgsim;
    const float ox = bottom ? -BOT_X0 : 0.f, oy = bottom ? -BOT_Y0 : 0.f, sw = bottom ? 320.f : 400.f, sh = 240.f, r = THICKNESS / 2;
    int n = 0;
    for (const Line& l : s.lines()) {
        if (l.horizontal) {
            const float y = l.lane + oy, x0 = l.pos + ox;
            if (!(y + r < 0 || y - r > sh || x0 + l.len < 0 || x0 > sw)) ++n;
        } else {
            const float x = l.lane + ox, y0 = l.pos + oy;
            if (!(x + r < 0 || x - r > sw || y0 + l.len < 0 || y0 > sh)) ++n;
        }
    }
    return n;
}

static void testBackground() {
    using namespace bgsim;
    Sim a(7), b(7), c(8);
    CHECK((int)a.lines().size() == H_TOP + H_BOTTOM + V_LINES);
    const float m = THICKNESS / 2;
    int horiz = 0, vert = 0;
    for (const Line& l : a.lines()) {
        if (l.horizontal) {
            ++horiz;  // los carriles horizontales nunca caen en el hueco entre las dos pantallas
            CHECK((l.lane >= m && l.lane <= TOP_H - m) || (l.lane >= BOT_Y0 + m && l.lane <= CANVAS_H - m));
        } else {
            ++vert;
            CHECK(l.lane >= m && l.lane <= CANVAS_W - m);
        }
        CHECK(l.len >= MIN_LEN && l.len <= MAX_LEN && l.speed >= MIN_SPEED && l.speed <= MAX_SPEED);
        CHECK(l.color >= 0 && l.color < COLOR_CHOICES && (l.dir == 1 || l.dir == -1));
    }
    CHECK(horiz == H_TOP + H_BOTTOM && vert == V_LINES);

    // determinista: mismo seed = mismo movimiento; otro seed = otro
    for (int i = 0; i < 3000; ++i) { a.update(1.f / 60); b.update(1.f / 60); c.update(1.f / 60); }
    bool same = true, diff = false;
    for (size_t i = 0; i < a.lines().size(); ++i) {
        same &= a.lines()[i].pos == b.lines()[i].pos && a.lines()[i].dir == b.lines()[i].dir;
        diff |= a.lines()[i].pos != c.lines()[i].pos;
    }
    CHECK(same);
    CHECK(diff);

    // 5 minutos: las líneas nunca se salen del recorrido, rebotan, y siempre hay líneas visibles en cada pantalla
    Sim s(1234);
    bool inRange = true;
    int minTop = 99, minBottom = 99;
    for (int i = 0; i < 60 * 60 * 5; ++i) {
        s.update(1.f / 60);
        for (const Line& l : s.lines()) {
            const float limit = l.horizontal ? CANVAS_W : CANVAS_H;
            inRange &= l.pos >= -MAX_LEN - 1.f && l.pos <= limit + 1.f;
        }
        minTop = std::min(minTop, bgVisible(s, false));
        minBottom = std::min(minBottom, bgVisible(s, true));
    }
    CHECK(inRange);
    CHECK(s.bounces() > 100);
    CHECK(minTop >= 3);     // nunca queda la pantalla superior sin fondo
    CHECK(minBottom >= 1);  // ni la inferior

    // un tirón del juego (p. ej. guardar en la SD) no hace saltar las líneas: el avance se acota
    Sim t1(5), t2(5);
    t1.update(10.f);
    t2.update(0.1f);
    bool clamped = true;
    for (size_t i = 0; i < t1.lines().size(); ++i) clamped &= t1.lines()[i].pos == t2.lines()[i].pos;
    CHECK(clamped);

    // rebote: una línea que sale por completo vuelve a entrar por el mismo borde en sentido contrario
    Sim r(3);
    int checked = 0;
    for (int i = 0; i < 60 * 60 * 2 && checked < 20; ++i) {
        std::vector<Line> before = r.lines();
        r.update(1.f / 60);
        for (size_t k = 0; k < before.size(); ++k)
            if (r.lines()[k].dir != before[k].dir) {
                const Line& l = r.lines()[k];
                const float limit = l.horizontal ? CANVAS_W : CANVAS_H;
                CHECK(l.dir == -before[k].dir);
                CHECK(l.dir == 1 ? std::fabs(l.pos + l.len) < 1.f : std::fabs(l.pos - limit) < 1.f);
                ++checked;
            }
    }
    CHECK(checked >= 20);
}

static void testHintsAndSettings() {
    LevelDef d;
    CHECK(parseLevelLine("3,3,0,0,2,0,0,1,2,1,0,2,2,2#0,0;1,0;2,0|0,1;1,1;2,1|0,2;1,2;2,2", d));
    CHECK(d.solution.size() == 3 && d.solution[0].size() == 3);
    Board b;
    b.load(d);
    CHECK(b.hasSolution());
    CHECK(!b.solved());
    CHECK(b.applyHint());
    CHECK(b.flowComplete(0) && !b.flowComplete(1) && b.moves() == 1);
    auto ev = b.takeEvents();
    CHECK(countEv(ev, BoardEvent::Connected) == 1);
    b.beginStroke(0, 2);
    b.dragTo(1, 2);
    b.endStroke();
    CHECK(b.moves() == 2 && !b.flowComplete(2));
    CHECK(b.applyHint());
    CHECK(b.flowComplete(1) && !b.flowComplete(2) && b.moves() == 3);
    CHECK(b.applyHint());
    CHECK(b.flowComplete(2) && b.solved() && b.moves() == 4);
    CHECK(!b.applyHint());  

    b.reset();
    b.beginStroke(0, 1);
    b.dragTo(0, 2);  
    b.endStroke();
    CHECK(b.applyHint());  
    CHECK(b.applyHint());  
    CHECK(b.flowComplete(0) && b.flowComplete(1));

    LevelDef e;
    CHECK(parseLevelLine("3,3,0,0,2,0,0,2,2,2#0,0;1,0;2,1|0,2;1,2;2,2", e));
    CHECK(e.solution.empty());
    Board nb;
    nb.load(e);
    CHECK(!nb.hasSolution() && !nb.applyHint());
    CHECK(parseLevelLine("3,3,0,0,2,0,0,2,2,2", e) && e.solution.empty());

    SaveData s;
    CHECK(s.hintsAvailable(0) == 0 && s.hintsAvailable(5) == 0 && s.hintsAvailable(6) == 1);  // 6 estrellas por pista
    CHECK(s.hintsAvailable(18) == 3);
    s.useHint();
    s.useHint();
    CHECK(s.hintsAvailable(18) == 1 && s.hintsAvailable(6) == 0); 
    CHECK(s.save("/tmp/ff_save_hints.txt"));
    SaveData s2;
    s2.load("/tmp/ff_save_hints.txt");
    CHECK(s2.hintsUsed() == 2 && s2.hintsAvailable(18) == 1);
    FILE* f = fopen("/tmp/ff_save_nohints.txt", "w");
    fprintf(f, "FFSAVE 2\npack01_classic.txt 4 1 1 5 0\n");
    fclose(f);
    SaveData s3;
    s3.load("/tmp/ff_save_nohints.txt");
    CHECK(s3.hintsUsed() == 0 && s3.get("pack01_classic.txt", 4).perfect);

    Settings st;
    st.sound = false;
    st.language = 1;
    st.palette = 1;
    CHECK(st.save("/tmp/ff_settings.txt"));
    Settings st2;
    st2.load("/tmp/ff_settings.txt");
    CHECK(!st2.sound && st2.language == 1 && st2.palette == 1);
    f = fopen("/tmp/ff_settings_bad.txt", "w");
    fprintf(f, "sound 1\nlanguage 9\npalette -3\nbasura 5\n");
    fclose(f);
    Settings st3;
    st3.load("/tmp/ff_settings_bad.txt");
    CHECK(st3.sound && st3.language == 0 && st3.palette == 0);
    Settings st4;
    st4.load("/tmp/no_existe.txt");  
    CHECK(st4.sound && st4.language == 0 && st4.palette == 0);
}

static void testMisc() {
    LevelDef d;
    CHECK(parseLevelLine("5,5,0,0,4,4", d));
    CHECK(!parseLevelLine("5,5,0,0,9,9", d));  
    CHECK(!parseLevelLine("5,5,0,0,0,0", d));  
    CHECK(!parseLevelLine("5,5,0,0,4", d));    
    CHECK(!parseLevelLine("hola", d));
    CHECK(isPerfect(4, 4));
    CHECK(!isPerfect(5, 4));

    SaveData s;
    s.update("p.txt", 3, false, 9, 50000);  
    CHECK(s.get("p.txt", 3).completed && !s.get("p.txt", 3).perfect);
    s.update("p.txt", 3, true, 5, 30000);   
    s.update("p.txt", 3, false, 12, 90000); 
    LevelRecord r = s.get("p.txt", 3);
    CHECK(r.completed && r.perfect && r.bestMoves == 5 && r.bestMs == 30000);
    s.update("p.txt", 4, false, 7, 1000);
    CHECK(s.completed("p.txt") == 2 && s.stars("p.txt") == 1);
    CHECK(!s.get("p.txt", 0).completed);
    CHECK(s.save("/tmp/ff_save_test.txt"));
    SaveData s2;
    s2.load("/tmp/ff_save_test.txt");
    r = s2.get("p.txt", 3);
    CHECK(r.completed && r.perfect && r.bestMoves == 5 && r.bestMs == 30000);
    CHECK(s2.get("p.txt", 4).completed && !s2.get("p.txt", 4).perfect);
    CHECK(s2.get("otro.txt", 0).completed == false);

    FILE* f = fopen("/tmp/ff_save_old.txt", "w");
    fprintf(f, "pack01_5x5.txt 0 3 20000\npack01_5x5.txt 1 0 0\npack01_5x5.txt 2 1 90000\n");
    fclose(f);
    SaveData s3;
    s3.load("/tmp/ff_save_old.txt");
    CHECK(s3.get("pack01_5x5.txt", 0).completed && !s3.get("pack01_5x5.txt", 0).perfect);
    CHECK(!s3.get("pack01_5x5.txt", 1).completed);
    CHECK(s3.get("pack01_5x5.txt", 2).completed && s3.get("pack01_5x5.txt", 2).bestMs == 90000);
}

static void testStarRule() {
    Board b;
    b.load(make3x3());
    b.beginStroke(0, 0); b.dragTo(2, 0); b.endStroke();  
    b.beginStroke(0, 2); b.dragTo(2, 2); b.endStroke();  
    CHECK(b.moves() == 2 && b.connectedCount() == 2);
    CHECK(isPerfect(b.moves(), b.numFlows()));

    b.reset();
    b.beginStroke(0, 0); b.dragTo(1, 0); b.endStroke();   
    b.beginStroke(1, 0); b.dragTo(2, 0); b.endStroke();
    b.beginStroke(0, 2); b.dragTo(2, 2); b.endStroke();
    CHECK(b.moves() == 3);
    CHECK(!isPerfect(b.moves(), b.numFlows()));

    b.reset();
    b.beginStroke(0, 0); b.endStroke();
    CHECK(b.moves() == 0);
}

int main() {
    testRules();
    testMisc();
    testStarRule();
    testHintsAndSettings();
    testAnimations();
    testBackground();
    testGenerator();
    testListMenu();
    testModesAndFades();
    testDailyAndTrialSave();
    testFonts();
    testPopDistribution();
    testEvents();
    testWavFiles();
    testStrings();
    std::vector<Pack> packs;
    CHECK(loadPacks("romfs/packs", packs));
    testStructure(packs);
    for (const Pack& p : packs) testPack(p);
    printf("\n%d comprobaciones, %d fallos\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
