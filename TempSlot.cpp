/**
 * @file TempSlot.cpp
 * @brief Temporary slot implementation
 */

#include "../header/TempSlot.h"

TempSlot::TempSlot() : count_(0), visible_(false) {
    for (int i = 0; i < MAX_TEMP_SLOTS; i++) {
        queue_[i] = -1;
    }
}

void TempSlot::init() {
    for (int i = 0; i < MAX_TEMP_SLOTS; i++) {
        queue_[i] = -1;
    }
    count_ = 0;
    visible_ = false;
}

void TempSlot::clear() {
    for (int i = 0; i < MAX_TEMP_SLOTS; i++) {
        queue_[i] = -1;
    }
    count_ = 0;
    visible_ = false;
}

void TempSlot::addCard(int id) {
    if (count_ < MAX_TEMP_SLOTS) {
        queue_[count_++] = id;
    }
}

int TempSlot::getCardId(int index) const {
    if (index < 0 || index >= count_) return -1;
    return queue_[index];
}

void TempSlot::removeAt(int index) {
    if (index < 0 || index >= count_) return;
    for (int i = index; i < count_ - 1; i++) {
        queue_[i] = queue_[i + 1];
    }
    count_--;
}

int TempSlot::getTotalHeight() const {
    return count_ * SLOT_H + (count_ > 0 ? (count_ - 1) * SLOT_GAP : 0);
}

void TempSlot::draw() {
    if (!visible_) return;

    setbkmode(OPAQUE);

    int totalH = getTotalHeight();
    int startY = 400 - totalH / 2;

    setlinecolor(RGB(100, 100, 100));
    setlinestyle(PS_SOLID, 2);
    rectangle(SLOT_X - 3, startY - 3, SLOT_X + SLOT_W + 3, startY + totalH + 3);

    for (int i = 0; i < count_; i++) {
        int x = SLOT_X;
        int y = startY + i * (SLOT_H + SLOT_GAP);

        int id = queue_[i];
        static const COLORREF COLORS[PATTERN_COUNT] = {
            RGB(220, 50, 50), RGB(220, 120, 50), RGB(220, 180, 50), RGB(50, 180, 50),
            RGB(50, 180, 150), RGB(50, 120, 220), RGB(150, 50, 220), RGB(220, 50, 150),
            RGB(180, 120, 80), RGB(100, 100, 100), RGB(80, 160, 80), RGB(220, 80, 80),
            RGB(80, 80, 200), RGB(200, 100, 150), RGB(100, 200, 200), RGB(150, 150, 80),
        };
        COLORREF color = COLORS[id % PATTERN_COUNT];

        setfillcolor(color);
        solidrectangle(x, y, x + SLOT_W, y + SLOT_H);
        setlinecolor(RGB(50, 50, 50));
        setlinestyle(PS_SOLID, 1);
        rectangle(x, y, x + SLOT_W, y + SLOT_H);

        settextstyle(20, 0, L"Arial");
        setbkcolor(color);
        setcolor(WHITE);
        wchar_t txt[4];
        swprintf_s(txt, L"%d", id + 1);
        outtextxy(x + SLOT_W / 2 - 10, y + SLOT_H / 2 - 10, txt);
    }
}

int TempSlot::hitTest(int mx, int my) const {
    if (!visible_) return -1;

    int totalH = getTotalHeight();
    int startY = 400 - totalH / 2;

    for (int i = 0; i < count_; i++) {
        int x = SLOT_X;
        int y = startY + i * (SLOT_H + SLOT_GAP);

        if (mx >= x && mx <= x + SLOT_W && my >= y && my <= y + SLOT_H) {
            return i;
        }
    }
    return -1;
}