/**
 * @file Card.cpp
 * @brief Card implementation
 */

#include "../header/Card.h"
#include <algorithm>

// ============================================================================
// Card Implementation
// ============================================================================
Card::Card()
    : id(0), layer(0), pixelX(0), pixelY(0),
    width(CARD_WIDTH), height(CARD_HEIGHT),
    shape(SHAPE_NORMAL), coverage(COV_FULL),
    eliminated(false), selected(false), face(FACE_FRONT),
    isExposed(true), uniqueId(0),
    isFrozen(false), frozenGroupId(-1), gridX(0), gridY(0) {
}

Card::Card(int pid, int px, int py, CoverageType cov)
    : id(pid), layer(0), pixelX(px), pixelY(py),
    width(CARD_WIDTH), height(CARD_HEIGHT),
    shape(SHAPE_NORMAL), coverage(cov),
    eliminated(false), selected(false), face(FACE_FRONT),
    isExposed(true), uniqueId(0),
    isFrozen(false), frozenGroupId(-1), gridX(0), gridY(0) {
}

Rect Card::getRect() const {
    return Rect{ pixelX, pixelY, width, height };
}

int Card::getRight() const {
    return pixelX + width;
}

int Card::getBottom() const {
    return pixelY + height;
}

// AABB矩形碰撞检测：判断鼠标点击坐标是否在卡牌范围内
bool Card::hitTest(int px, int py) const {
    if (eliminated || face == FACE_BACK) return false;  // 已消除或背面的卡不响应点击
    return px >= pixelX && px <= getRight() && py >= pixelY && py <= getBottom();
}

// 判断这张卡是否被另一张卡牌遮挡（用于检测是否可以点击）
bool Card::isCoveredBy(const Card& upper) const {
    if (upper.eliminated) return false;  // 上层卡已消除则不产生遮挡
    Rect myRect = getRect();
    Rect upperRect = upper.getRect();
    return myRect.intersects(upperRect);  // 两个矩形相交则说明被遮挡
}

bool Card::isPointCoveredBy(const Card& upper, int testX, int testY) const {
    if (testX < pixelX || testX > getRight() || testY < pixelY || testY > getBottom()) {
        return false;
    }
    return isCoveredBy(upper);
}

COLORREF Card::getBrightnessColor(float factor) const {
    COLORREF baseColor = getPatternColor();
    return adjustBrightness(baseColor, factor);
}

COLORREF Card::getPatternColor() const {
    // Premium 2026 color palette - vibrant and saturated
    static const COLORREF PATTERN_COLORS[PATTERN_COUNT] = {
        RGB(255, 80, 80),    // Vibrant red
        RGB(255, 140, 60),   // Orange
        RGB(255, 200, 60),   // Gold
        RGB(80, 200, 100),   // Mint green
        RGB(60, 180, 200),   // Teal
        RGB(100, 140, 255),  // Sky blue
        RGB(180, 100, 255),  // Purple
        RGB(255, 100, 180),  // Pink
        RGB(200, 160, 100),  // Tan
        RGB(150, 150, 150),  // Silver
        RGB(120, 200, 120),  // Lime
        RGB(255, 120, 100),  // Coral
        RGB(120, 120, 240),  // Indigo
        RGB(240, 140, 180),  // Rose
        RGB(100, 220, 220),  // Cyan
        RGB(200, 180, 100),  // Olive
    };
    return PATTERN_COLORS[id % PATTERN_COUNT];
}

// ============================================================================
// CardStack Implementation
// ============================================================================
Card* CardStack::getTopCard() {
    if (empty()) return nullptr;
    return &cards.back();
}

const Card* CardStack::getTopCard() const {
    if (empty()) return nullptr;
    return &cards.back();
}

int CardStack::stackSize() const {
    return static_cast<int>(cards.size());
}

bool CardStack::empty() const {
    return cards.empty();
}

bool CardStack::isFull() const {
    return stackSize() >= MAX_STACK;
}

void CardStack::pushCard(const Card& card) {
    if (!isFull()) {
        cards.push_back(card);
    }
}

Card CardStack::popCard() {
    Card c;
    if (!empty()) {
        c = cards.back();
        cards.pop_back();
    }
    return c;
}

Card* CardStack::getCardAt(int idx) {
    if (idx < 0 || idx >= stackSize()) return nullptr;
    return &cards[idx];
}

const Card* CardStack::getCardAt(int idx) const {
    if (idx < 0 || idx >= stackSize()) return nullptr;
    return &cards[idx];
}