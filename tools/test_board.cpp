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
    CHECK(packs.size() == 14);
    for (const Pack& p : packs) {
        const bool intro = (p.name == "Classic Pack" || p.name == "Bonus Pack");
        const bool prog = (p.name == "Rainbow Pack" || p.name == "Interval Pack");
        const bool mega = p.name.find("Mega") != std::string::npos;
        CHECK(p.group == (intro ? "Intro" : prog ? "Progression" : mega ? "Mega" : "Manias"));
        if (intro) CHECK(p.g > p.r && p.g > p.b);   // green
        else if (prog) CHECK(p.b > p.r && p.b > p.g);  // blue
        else CHECK(p.r > p.g && p.r > p.b);         // red
    }
    for (const Pack& p : packs) {
        if (p.name == "Classic Pack" || p.name == "Bonus Pack") {
            CHECK(p.levels.size() == 150);
            for (size_t i = 0; i < p.levels.size(); ++i) CHECK(p.levels[i].w == 5 + (int)(i / 30));
        } else if (p.name == "Rainbow Pack") {   // 5 6 7 8 9 8 7 6 and again
            static const int SEQ[8] = {5, 6, 7, 8, 9, 8, 7, 6};
            CHECK(p.levels.size() == 120);
            for (size_t i = 0; i < p.levels.size(); ++i) CHECK(p.levels[i].w == SEQ[i % 8]);
        } else if (p.name == "Interval Pack") {  // 6 6 6 9 9 and again
            static const int SEQ[5] = {6, 6, 6, 9, 9};
            CHECK(p.levels.size() == 150);
            for (size_t i = 0; i < p.levels.size(); ++i) CHECK(p.levels[i].w == SEQ[i % 5]);
        } else {                                 // Manias (150) and Mega Manias (450): one size per pack
            const int n = atoi(p.name.c_str());
            CHECK(p.levels.size() == (p.name.find("Mega") != std::string::npos ? 450u : 150u));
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
            CHECK(d.w == size && d.h == size && (k == size - 1 || k == size || (size == 9 && k == 10)));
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

    for (int idx = 0; idx < dailyCount(20261107); ++idx) {
        LevelDef a = dailyLevel(20261107, idx), b2 = dailyLevel(20261107, idx), c = dailyLevel(20261108, idx);
        const int sz = dailySize(20261107, idx);
        CHECK(sz >= 5 && sz <= 9 && a.w == sz && a.h == sz && !a.solution.empty());
        CHECK(dailySize(20261107, idx) == sz);  // estable
        bool same = a.flows.size() == b2.flows.size(), diff = a.w != c.w || a.flows.size() != c.flows.size();
        for (size_t i = 0; same && i < a.flows.size(); ++i) same = a.flows[i].a == b2.flows[i].a && a.flows[i].b == b2.flows[i].b;
        for (size_t i = 0; !diff && i < a.flows.size(); ++i) diff = !(a.flows[i].a == c.flows[i].a && a.flows[i].b == c.flows[i].b);
        CHECK(same);
        CHECK(diff);
    }
    {   
        int count[10] = {0};
        bool allSolvable = true;
        for (int day = 0; day < 60; ++day)
            for (int idx = 0; idx < dailyCount(20260101 + day); ++idx) {
                const int ymd = 20260101 + day;
                const int sz = dailySize(ymd, idx);
                CHECK(sz >= 5 && sz <= 9);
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
        for (int sz = 5; sz <= 9; ++sz) CHECK(count[sz] >= 40 && count[sz] <= 140);  
        bool someRepeat = false;
        for (int day = 0; day < 60 && !someRepeat; ++day)
            for (int i = 0; i < dailyCount(20260101 + day); ++i)
                for (int j = i + 1; j < dailyCount(20260101 + day); ++j)
                    someRepeat |= dailySize(20260101 + day, i) == dailySize(20260101 + day, j);
        CHECK(someRepeat);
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

static void testStreaksAndWeekly() {
    // number of daily puzzles: 2..12, stable
    bool inRange = true, stable = true;
    int seen[DAILY_MAX + 1] = {0};
    for (int day = 0; day < 400; ++day) {
        const int ymd = ymdFromDayNumber(dayNumber(20260101) + day);
        const int n = dailyCount(ymd);
        inRange &= n >= DAILY_MIN && n <= DAILY_MAX;
        stable &= n == dailyCount(ymd);
        if (n >= 0 && n <= DAILY_MAX) ++seen[n];
    }
    CHECK(inRange && stable);
    for (int n = DAILY_MIN; n <= DAILY_MAX; ++n) CHECK(seen[n] > 0);

    // dates: days since 1970 and back, weeks start on Monday
    CHECK(dayNumber(19700101) == 0 && dayNumber(20000301) == 11017);
    CHECK(ymdFromDayNumber(dayNumber(20240229)) == 20240229 && ymdFromDayNumber(dayNumber(19991231)) == 19991231);
    CHECK(weekStart(20261129) == 20261123 && weekStart(20261123) == 20261123 && weekStart(20261130) == 20261130);
    CHECK(weekStart(20270103) == 20261228 && weekStart(20240301) == 20240226);

    // daily streak: counts consecutive days with ALL puzzles completed
    SaveData s;
    auto fullDay = [&](int ymd) { for (int i = 0; i < dailyCount(ymd); ++i) s.dailyComplete(ymd, i); };
    fullDay(20261230); fullDay(20261231); fullDay(20270101);
    CHECK(s.streakCurrent(20270101) == 3 && s.streakBest() == 3 && s.daysPlayed() == 3);
    CHECK(s.streakCurrent(20270102) == 3);   // you can still play today
    CHECK(s.streakCurrent(20270103) == 0);   // a day was skipped
    fullDay(20270105);
    CHECK(s.streakCurrent(20270105) == 1 && s.streakBest() == 3 && s.daysPlayed() == 4);

    // weekly puzzles: 30 levels of 5x5..9x9, +5 hints for the whole week, one streak per week
    const int w = 20261123;
    bool sizes = true;
    for (int i = 0; i < WEEKLY_COUNT; ++i) {
        const int n = weeklySize(w, i);
        sizes &= n >= 5 && n <= 9 && weeklySize(w, i) == n;
        if (i < 6) { LevelDef d = weeklyLevel(w, i); CHECK(d.w == n && !d.solution.empty()); }
    }
    CHECK(sizes);
    SaveData t;
    const int h0 = t.hintsAvailable(0);
    for (int i = 0; i < WEEKLY_COUNT - 1; ++i) CHECK(!t.weeklyComplete(w, i));
    CHECK(t.weeklyRemaining(w) == 1 && !t.weeklyComplete(w, 3));   // repeating one does nothing
    CHECK(t.weeklyComplete(w, WEEKLY_COUNT - 1));
    CHECK(t.hintsAvailable(0) == h0 + 5 && t.weeklyRemaining(w) == 0 && t.weeklyDone(w, 5));
    CHECK(t.weeklyRemaining(w + 7) == WEEKLY_COUNT);                // new week: all open again
    CHECK(t.weeklyStreakCurrent(20261130) == 1 && t.weeklyStreakCurrent(20261207) == 0);
    for (int i = 0; i < WEEKLY_COUNT; ++i) t.weeklyComplete(20261130, i);   
    for (int i = 0; i < WEEKLY_COUNT; ++i) t.weeklyComplete(20261207, i);
    CHECK(t.weeklyStreakCurrent(20261207) == 3 && t.weeklyStreakBest() == 3 && t.weeksPlayed() == 3);
    CHECK(t.save("/tmp/ff_save_weekly.txt"));
    SaveData u;
    u.load("/tmp/ff_save_weekly.txt");
    CHECK(u.weeklyStreakBest() == 3 && u.weeksPlayed() == 3 && u.weeklyDone(20261207, 7));
    CHECK(u.hintsAvailable(0) == t.hintsAvailable(0) && u.streakBest() == 0);
}

static void testDailyAndTrialSave() {
    SaveData s;
    const int day = 20261107;
    s.dailySync(day);
    const int nd = dailyCount(day);
    CHECK(s.dailyRemaining(day) == nd && !s.dailyDone(day, 0));
    CHECK(!s.dailyComplete(day, 0));       
    CHECK(s.dailyDone(day, 0) && s.dailyRemaining(day) == nd - 1);
    CHECK(!s.dailyComplete(day, 0));       
    for (int i = 1; i < nd - 1; ++i) CHECK(!s.dailyComplete(day, i));
    CHECK(s.hintsAvailable(0) == 0);
    CHECK(s.dailyComplete(day, nd - 1));  
    CHECK(s.dailyRemaining(day) == 0 && s.hintsAvailable(0) == 1 && s.hintsAvailable(12) == 2);  
    CHECK(!s.dailyComplete(day, 1));       
    CHECK(s.hintsAvailable(0) == 1);

    s.ttUpdate(5, 30, 7);
    CHECK(s.save("/tmp/ff_save_daily.txt"));
    SaveData s2;
    s2.load("/tmp/ff_save_daily.txt");
    CHECK(s2.dailyRemaining(day) == 0 && s2.hintsAvailable(0) == 1 && s2.ttBest(5, 30) == 7);

    s2.dailySync(day + 1);
    CHECK(s2.dailyRemaining(day + 1) == dailyCount(day + 1) && s2.hintsAvailable(0) == 1);
    CHECK(s2.dailyRemaining(day) == dailyCount(day)); 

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
            ++horiz;  
            CHECK((l.lane >= m && l.lane <= TOP_H - m) || (l.lane >= BOT_Y0 + m && l.lane <= CANVAS_H - m));
        } else {
            ++vert;
            CHECK(l.lane >= m && l.lane <= CANVAS_W - m);
        }
        CHECK(l.len >= MIN_LEN && l.len <= MAX_LEN && l.speed >= MIN_SPEED && l.speed <= MAX_SPEED);
        CHECK(l.color >= 0 && l.color < COLOR_CHOICES && (l.dir == 1 || l.dir == -1));
    }
    CHECK(horiz == H_TOP + H_BOTTOM && vert == V_LINES);

    for (int i = 0; i < 3000; ++i) { a.update(1.f / 60); b.update(1.f / 60); c.update(1.f / 60); }
    bool same = true, diff = false;
    for (size_t i = 0; i < a.lines().size(); ++i) {
        same &= a.lines()[i].pos == b.lines()[i].pos && a.lines()[i].dir == b.lines()[i].dir;
        diff |= a.lines()[i].pos != c.lines()[i].pos;
    }
    CHECK(same);
    CHECK(diff);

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
    CHECK(minTop >= 3);     
    CHECK(minBottom >= 1);  

    Sim t1(5), t2(5);
    t1.update(10.f);
    t2.update(0.1f);
    bool clamped = true;
    for (size_t i = 0; i < t1.lines().size(); ++i) clamped &= t1.lines()[i].pos == t2.lines()[i].pos;
    CHECK(clamped);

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
    CHECK(s.hintsAvailable(0) == 0 && s.hintsAvailable(11) == 0 && s.hintsAvailable(12) == 1);
    CHECK(s.hintsAvailable(36) == 3);
    s.useHint();
    s.useHint();
    CHECK(s.hintsAvailable(36) == 1 && s.hintsAvailable(12) == 0); 
    CHECK(s.save("/tmp/ff_save_hints.txt"));
    SaveData s2;
    s2.load("/tmp/ff_save_hints.txt");
    CHECK(s2.hintsUsed() == 2 && s2.hintsAvailable(36) == 1);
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
    testStreaksAndWeekly();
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