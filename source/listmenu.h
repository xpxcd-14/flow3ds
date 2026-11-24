#pragma once

#include <vector>

struct ListRow {
    bool header;
    int id;
    float y;
};

class ListMenu {
public:
    static constexpr float TOP = 8.f, HEADER_H = 25.f, HEADER_PAD = 5.f, ITEM_H = 25.5f, SECTION_GAP = 12.f;
    static constexpr float VIEW_H = 240.f;

    void clear();
    void addHeader(int id);
    void addItem(int id);

    const std::vector<ListRow>& rows() const { return rows_; }
    float scroll() const { return scroll_; }
    float contentHeight() const { return contentH_; }

    bool hasItem(int id) const;
    void ensureVisible(int itemId);
    int itemAt(float screenY) const;
    int step(int itemId, int dir) const;
    int firstItem() const;

private:
    std::vector<ListRow> rows_;
    float nextY_ = TOP;
    float contentH_ = TOP;
    float scroll_ = 0.f;
};
