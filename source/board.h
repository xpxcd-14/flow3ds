#pragma once

#include <cstdint>
#include <vector>

struct Point {
    int x = 0, y = 0;
};
inline bool operator==(const Point& a, const Point& b) { return a.x == b.x && a.y == b.y; }

struct FlowDef {
    Point a, b;
};

struct LevelDef {
    int w = 0, h = 0;
    std::vector<FlowDef> flows;
    std::vector<std::vector<Point>> solution;
};

inline bool isPerfect(int moves, int flows) { return moves <= flows; }

int popIndexForStreak(int streak, int flows);

enum class BoardEvent {
    Connected,
    Broken,
    CutOther,
};

class Board {
public:
    void load(const LevelDef& def);
    void reset();

    bool beginStroke(int x, int y);
    void dragTo(int x, int y);
    void endStroke();
    bool strokeActive() const { return active_ >= 0; }

    // HINTS
    bool hasSolution() const;
    // solves 1, counts as a move. returns false if there's nothing to do
    bool applyHint();

    // status
    bool solved() const;  // all flows connected and board full
    int width() const { return w_; }
    int height() const { return h_; }
    int numFlows() const { return (int)def_.flows.size(); }
    const FlowDef& flowDef(int c) const { return def_.flows[c]; }
    int ownerAt(int x, int y) const { return owner_[y * w_ + x]; }
    int endpointAt(int x, int y) const { return endpoint_[y * w_ + x]; }
    const std::vector<Point>& path(int c) const { return paths_[c]; }
    bool flowComplete(int c) const;
    int connectedCount() const;
    int filledCount() const;
    int percentFilled() const;
    int activeColor() const { return active_; }
    int moves() const { return moves_; }

    // returns (and clears) the events that have occurred since the last call in order.
    std::vector<BoardEvent> takeEvents();

private:
    int idx(int x, int y) const { return y * w_ + x; }
    bool inBounds(int x, int y) const { return x >= 0 && y >= 0 && x < w_ && y < h_; }
    void truncate(int c, size_t newLen);
    bool stepTo(int x, int y);
    bool stepToImpl(int x, int y);
    void syncCompletion();

    LevelDef def_;
    int w_ = 0, h_ = 0;
    std::vector<int> owner_;
    std::vector<int> endpoint_;
    std::vector<std::vector<Point>> paths_;
    int active_ = -1;
    bool changed_ = false;
    int moves_ = 0;
    std::vector<bool> wasComplete_;
    std::vector<BoardEvent> events_;
};
