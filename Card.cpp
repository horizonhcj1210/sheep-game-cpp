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

bool Card::hitTest(int px, int py) const {
    if (eliminated || face == FACE_BACK) return false;
    return px >= pixelX && px <= getRight() && py >= pixelY && py <= getBottom();
}

bool Card::isCoveredBy(const Card& upper) const {
    if (upper.eliminated) return false;

    Rect myRect = getRect();
    Rect upperRect = upper.getRect();

    return myRect.intersects(upperRect);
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
    static const COLORREF PATTERN_COLORS[PATTERN_COUNT] = {
        RGB(220, 50, 50), RGB(220, 120, 50), RGB(220, 180, 50), RGB(50, 180, 50),
        RGB(50, 180, 150), RGB(50, 120, 220), RGB(150, 50, 220), RGB(220, 50, 150),
        RGB(180, 120, 80), RGB(100, 100, 100), RGB(80, 160, 80), RGB(220, 80, 80),
        RGB(80, 80, 200), RGB(200, 100, 150), RGB(100, 200, 200), RGB(150, 150, 80),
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