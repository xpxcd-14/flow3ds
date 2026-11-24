#include "listmenu.h"

#include <algorithm>

void ListMenu::clear() {
    rows_.clear();
    nextY_ = TOP;
    contentH_ = TOP;
    scroll_ = 0.f;
}

void ListMenu::addHeader(int id) {
    if (!rows_.empty()) nextY_ += SECTION_GAP;
    rows_.push_back({true, id, nextY_});
    nextY_ += HEADER_H + HEADER_PAD;
    contentH_ = nextY_ + 6.f;
}

void ListMenu::addItem(int id) {
    rows_.push_back({false, id, nextY_});
    nextY_ += ITEM_H;
    contentH_ = nextY_ + 6.f;
}

bool ListMenu::hasItem(int id) const {
    for (const ListRow& r : rows_)
        if (!r.header && r.id == id) return true;
    return false;
}

int ListMenu::firstItem() const {
    for (const ListRow& r : rows_)
        if (!r.header) return r.id;
    return -1;
}

void ListMenu::ensureVisible(int itemId) {
    int idx = -1;
    for (int i = 0; i < (int)rows_.size(); ++i)
        if (!rows_[(size_t)i].header && rows_[(size_t)i].id == itemId) idx = i;
    if (idx < 0) return;
    float top = rows_[(size_t)idx].y - 4.f;
    const float bottom = rows_[(size_t)idx].y + ITEM_H + 4.f;
    if (idx > 0 && rows_[(size_t)idx - 1].header) top = rows_[(size_t)idx - 1].y - 4.f; 
    if (top <= TOP) top = 0.f;
    if (bottom - scroll_ > VIEW_H) scroll_ = bottom - VIEW_H;
    if (top - scroll_ < 0.f) scroll_ = top;
    scroll_ = std::max(0.f, std::min(scroll_, std::max(0.f, contentH_ - VIEW_H)));
}

int ListMenu::itemAt(float screenY) const {
    const float y = screenY + scroll_;
    for (const ListRow& r : rows_)
        if (!r.header && y >= r.y && y < r.y + ITEM_H) return r.id;
    return -1;
}

int ListMenu::step(int itemId, int dir) const {
    std::vector<int> items;
    for (const ListRow& r : rows_)
        if (!r.header) items.push_back(r.id);
    if (items.empty()) return -1;
    int pos = 0;
    for (int i = 0; i < (int)items.size(); ++i)
        if (items[(size_t)i] == itemId) pos = i;
    const int n = (int)items.size();
    return items[(size_t)((pos + dir % n + n) % n)];
}
