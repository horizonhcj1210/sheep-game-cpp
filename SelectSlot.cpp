/**
 * @file SelectSlot.cpp
 * @brief Select slot implementation
 */

#include "../header/SelectSlot.h"

SelectSlot::SelectSlot() : count_(0) {
    for (int i = 0; i < SELECT_QUEUE_SIZE; i++) {
        queue_[i] = -1;
    }
}

void SelectSlot::init() {
    for (int i = 0; i < SELECT_QUEUE_SIZE; i++) {
        queue_[i] = -1;
    }
    count_ = 0;
}

void SelectSlot::addCard(int id) {
    if (count_ < SELECT_QUEUE_SIZE) {
        queue_[count_++] = id;
    }
}

void SelectSlot::removeAt(int index) {
    if (index < 0 || index >= count_) return;

    for (int i = index; i < count_ - 1; i++) {
        queue_[i] = queue_[i + 1];
    }
    count_--;
}

void SelectSlot::clear() {
    for (int i = 0; i < SELECT_QUEUE_SIZE; i++) {
        queue_[i] = -1;
    }
    count_ = 0;
}

void SelectSlot::draw() {
    setbkmode(OPAQUE);

    // Draw each card slot (no gaps)
    for (int i = 0; i < SELECT_QUEUE_SIZE; i++) {
        int x = QUEUE_X + i * CARD_W;
        int y = QUEUE_Y;

        if (i < count_ && queue_[i] != -1) {
            int id = queue_[i];

            static const COLORREF COLORS[PATTERN_COUNT] = {
                RGB(220, 50, 50), RGB(220, 120, 50), RGB(220, 180, 50), RGB(50, 180, 50),
                RGB(50, 180, 150), RGB(50, 120, 220), RGB(150, 50, 220), RGB(220, 50, 150),
                RGB(180, 120, 80), RGB(100, 100, 100), RGB(80, 160, 80), RGB(220, 80, 80),
                RGB(80, 80, 200), RGB(200, 100, 150), RGB(100, 200, 200), RGB(150, 150, 80),
            };
            COLORREF color = COLORS[id % PATTERN_COUNT];

            setfillcolor(color);
            solidrectangle(x, y, x + CARD_W, y + CARD_H);

            setlinecolor(RGB(50, 50, 50));
            setlinestyle(PS_SOLID, 1);
            rectangle(x, y, x + CARD_W, y + CARD_H);

            settextstyle(20, 0, L"Arial");
            setbkcolor(color);
            setcolor(WHITE);
            wchar_t txt[4];
            swprintf_s(txt, L"%d", id + 1);
            outtextxy(x + CARD_W / 2 - 10, y + CARD_H / 2 - 10, txt);
        } else {
            setfillcolor(RGB(80, 80, 80));
            solidrectangle(x, y, x + CARD_W, y + CARD_H);

            setlinecolor(RGB(100, 100, 100));
            setlinestyle(PS_SOLID, 1);
            rectangle(x, y, x + CARD_W, y + CARD_H);

            settextstyle(16, 0, L"Arial");
            setbkcolor(RGB(80, 80, 80));
            setcolor(RGB(120, 120, 120));
            outtextxy(x + CARD_W / 2 - 10, y + CARD_H / 2 - 8, L"-");
        }
    }

    // Draw outer border for the whole slot
    setlinecolor(RGB(100, 100, 100));
    setlinestyle(PS_SOLID, 3);
    rectangle(QUEUE_X - 3, QUEUE_Y - 3, QUEUE_X + TOTAL_W + 3, QUEUE_Y + CARD_H + 3);
}

int SelectSlot::hitTest(int mx, int my) const {
    for (int i = 0; i < SELECT_QUEUE_SIZE; i++) {
        int x = QUEUE_X + i * CARD_W;
        int y = QUEUE_Y;

        if (mx >= x && mx <= x + CARD_W && my >= y && my <= y + CARD_H) {
            return i;
        }
    }
    return -1;
}