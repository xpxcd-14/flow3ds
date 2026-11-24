#include "board.h"

#include <cstdlib>

int popIndexForStreak(int streak, int flows) {
    if (flows <= 0) return 0;
    if (streak < 0) streak = 0;
    if (streak >= flows) streak = flows - 1;
    if (flows < 4) {
        if (flows == 1) return 0;
        return (streak * 3 + (flows - 1) / 2) / (flows - 1);
    }
    int counts[4];
    const int base = flows / 4, extra = flows % 4;
    for (int& n : counts) n = base;
    static const int order[3] = {0, 3, 1};
    for (int i = 0; i < extra; ++i) counts[order[i]]++;
    for (int i = 0; i < 4; ++i) {
        if (streak < counts[i]) return i;
        streak -= counts[i];
    }
    return 3;
}

static int findIndex(const std::vector<Point>& p, int x, int y) {
    for (size_t i = 0; i < p.size(); ++i)
        if (p[i].x == x && p[i].y == y) return (int)i;
    return -1;
}

static int sgn(int v) { return (v > 0) - (v < 0); }

void Board::load(const LevelDef& def) {
    def_ = def;
    reset();
}

void Board::reset() {
    w_ = def_.w;
    h_ = def_.h;
    owner_.assign((size_t)w_ * h_, -1);
    endpoint_.assign((size_t)w_ * h_, -1);
    paths_.assign(def_.flows.size(), std::vector<Point>());
    for (size_t i = 0; i < def_.flows.size(); ++i) {
        endpoint_[idx(def_.flows[i].a.x, def_.flows[i].a.y)] = (int)i;
        endpoint_[idx(def_.flows[i].b.x, def_.flows[i].b.y)] = (int)i;
    }
    active_ = -1;
    changed_ = false;
    moves_ = 0;
    wasComplete_.assign(def_.flows.size(), false);
    events_.clear();
}

std::vector<BoardEvent> Board::takeEvents() {
    std::vector<BoardEvent> out;
    out.swap(events_);
    return out;
}

void Board::syncCompletion() {
    for (int c = 0; c < numFlows(); ++c) {
        const bool now = flowComplete(c);
        if (now && !wasComplete_[c]) events_.push_back(BoardEvent::Connected);
        else if (!now && wasComplete_[c]) events_.push_back(BoardEvent::Broken);
        wasComplete_[c] = now;
    }
}

void Board::truncate(int c, size_t newLen) {
    auto& p = paths_[c];
    while (p.size() > newLen) {
        owner_[idx(p.back().x, p.back().y)] = -1;
        p.pop_back();
    }
}

bool Board::flowComplete(int c) const {
    const auto& p = paths_[c];
    return p.size() >= 2 && endpoint_[idx(p.back().x, p.back().y)] == c;
}

bool Board::beginStroke(int x, int y) {
    if (!inBounds(x, y)) return false;
    const int i = idx(x, y);
    const int ep = endpoint_[i];
    const int ow = owner_[i];

    if (ep >= 0) {
        if (paths_[ep].size() > 1) changed_ = true;
        truncate(ep, 0);
        paths_[ep].push_back({x, y});
        owner_[i] = ep;
        active_ = ep;
        syncCompletion();
        return true;
    }
    if (ow >= 0) {
        const int k = findIndex(paths_[ow], x, y);
        if (k >= 0 && (size_t)(k + 1) < paths_[ow].size()) {
            truncate(ow, (size_t)k + 1);
            changed_ = true;
        }
        active_ = ow;
        syncCompletion();
        return true;
    }
    return false;
}

bool Board::stepTo(int nx, int ny) {
    const bool moved = stepToImpl(nx, ny);
    if (moved) syncCompletion();
    return moved;
}

bool Board::stepToImpl(int nx, int ny) {
    if (!inBounds(nx, ny)) return false;
    auto& p = paths_[active_];
    const Point head = p.back();
    if (std::abs(nx - head.x) + std::abs(ny - head.y) != 1) return false;

    if (p.size() >= 2 && p[p.size() - 2].x == nx && p[p.size() - 2].y == ny) {
        truncate(active_, p.size() - 1);
        changed_ = true;
        return true;
    }
    if (flowComplete(active_)) return false;

    const int ni = idx(nx, ny);
    const int ep = endpoint_[ni];
    if (ep >= 0 && ep != active_) return false;

    const int ow = owner_[ni];
    if (ow == active_) {
        const int k = findIndex(p, nx, ny);
        truncate(active_, (size_t)k + 1);
        changed_ = true;
        return true;
    }
    if (ow >= 0) {
        const int k = findIndex(paths_[ow], nx, ny);
        if (k > 0) {
            truncate(ow, (size_t)k);
            events_.push_back(BoardEvent::CutOther);
        }
    }
    p.push_back({nx, ny});
    owner_[ni] = active_;
    changed_ = true;
    return true;
}

void Board::dragTo(int x, int y) {
    if (active_ < 0 || !inBounds(x, y)) return;
    for (int guard = 0; guard < w_ + h_ + 2; ++guard) {
        const Point head = paths_[active_].back();
        if (head.x == x && head.y == y) break;
        const int dx = x - head.x, dy = y - head.y;
        Point n1 = head, n2 = head;
        bool hasAlt = false;
        if (std::abs(dx) >= std::abs(dy)) {
            n1.x += sgn(dx);
            if (dy != 0) { n2.y += sgn(dy); hasAlt = true; }
        } else {
            n1.y += sgn(dy);
            if (dx != 0) { n2.x += sgn(dx); hasAlt = true; }
        }
        if (!stepTo(n1.x, n1.y)) {
            if (!hasAlt || !stepTo(n2.x, n2.y)) break;
        }
    }
}

void Board::endStroke() {
    if (changed_) ++moves_;
    changed_ = false;
    active_ = -1;
}

bool Board::hasSolution() const {
    return !def_.solution.empty() && def_.solution.size() == def_.flows.size();
}

bool Board::applyHint() {
    if (!hasSolution() || solved() || active_ >= 0) return false;
    int pick = -1;
    for (int c = 0; c < numFlows() && pick < 0; ++c)
        if (!flowComplete(c)) pick = c;
    if (pick < 0) {
        for (int c = 0; c < numFlows() && pick < 0; ++c) {
            const auto& cur = paths_[c];
            const auto& sol = def_.solution[c];
            bool same = cur.size() == sol.size();
            bool rev = same;
            for (size_t i = 0; same || rev; ++i) {
                if (i >= sol.size()) break;
                if (same && !(cur[i] == sol[i])) same = false;
                if (rev && !(cur[i] == sol[sol.size() - 1 - i])) rev = false;
            }
            if (!same && !rev) pick = c;
        }
    }
    if (pick < 0) return false;

    const auto& sol = def_.solution[pick];
    if (!beginStroke(sol[0].x, sol[0].y)) return false;
    for (size_t i = 1; i < sol.size(); ++i) dragTo(sol[i].x, sol[i].y);
    endStroke();
    return true;
}

int Board::connectedCount() const {
    int n = 0;
    for (int c = 0; c < numFlows(); ++c) n += flowComplete(c) ? 1 : 0;
    return n;
}

int Board::filledCount() const {
    int n = 0;
    for (int v : owner_) n += (v >= 0) ? 1 : 0;
    return n;
}

int Board::percentFilled() const {
    const int total = w_ * h_;
    return total ? (filledCount() * 100) / total : 0;
}

bool Board::solved() const {
    return numFlows() > 0 && connectedCount() == numFlows() && filledCount() == w_ * h_;
}
