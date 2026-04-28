/**
 * @file CardPool.cpp
 * @brief Card pool implementation
 */

#include "../header/CardPool.h"
#include <algorithm>

CardPool::CardPool() : count_(0), isAnimating_(false), animProgress_(0), emptySlotIndex_(-1) {
    for (int i = 0; i < POOL_MAX; i++) {
        slots_[i] = -1;
    }
}

void CardPool::init() {
    for (int i = 0; i < POOL_MAX; i++) {
        slots_[i] = -1;
    }
    count_ = 0;
    isAnimating_ = false;
    animProgress_ = 0;
    emptySlotIndex_ = -1;
}

void CardPool::addCard(int id) {
    for (int i = 0; i < POOL_MAX; i++) {
        if (slots_[i] == -1) {
            slots_[i] = id;
            count_++;
            break;
        }
    }
}

int CardPool::removeCard(int slotIndex) {
    if (slotIndex < 0 || slotIndex >= POOL_MAX) return -1;
    if (slots_[slotIndex] == -1) return -1;

    int removedId = slots_[slotIndex];
    slots_[slotIndex] = -1;
    count_--;

    compactLeft(slotIndex);

    return removedId;
}

void CardPool::compactLeft(int removedIndex) {
    for (int i = removedIndex; i < POOL_MAX - 1; i++) {
        slots_[i] = slots_[i + 1];
    }
    slots_[POOL_MAX - 1] = -1;
}

void CardPool::startLeftCompact() {
    isAnimating_ = true;
    animProgress_ = 0;
}

void CardPool::updateAnimation(int deltaTime) {
    if (!isAnimating_) return;

    animProgress_ += deltaTime;
    if (animProgress_ >= ANIM_MOVE_DURATION) {
        animProgress_ = ANIM_MOVE_DURATION;
        isAnimating_ = false;
    }
}

void CardPool::draw(bool isWarning) const {
    (void)isWarning;

    for (int i = 0; i < POOL_MAX; i++) {
        int x = getSlotX(i);
        int y = getSlotY(i);

        if (slots_[i] != -1) {
            int id = slots_[i];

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
}

int CardPool::hitTest(int mx, int my) const {
    for (int i = 0; i < POOL_MAX; i++) {
        if (slots_[i] == -1) continue;

        int x = getSlotX(i);
        int y = getSlotY(i);

        if (mx >= x && mx <= x + CARD_W && my >= y && my <= y + CARD_H) {
            return i;
        }
    }
    return -1;
}