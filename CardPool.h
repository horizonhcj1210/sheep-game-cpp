/**
 * @file CardPool.h
 * @brief Card pool management
 */

#pragma once

#include "Common.h"
#include <vector>
#include <QImage>

class CardPool {
public:
    static constexpr int POOL_X = 50;
    static constexpr int POOL_Y = 520;
    static constexpr int CARD_W = 60;
    static constexpr int CARD_H = 80;
    static constexpr int SLOT_GAP = 10;

    CardPool();

    void init();
    int getSize() const;
    bool isFull() const;
    bool isAlmostFull() const;
    bool isEmpty() const;

    void addCard(int id);
    int removeCard(int slotIndex);
    int getCardId(int slotIndex) const;
    int getSlotX(int slotIndex) const;
    int getSlotY(int slotIndex) const;

    void startLeftCompact();
    void updateAnimation(int deltaTime);
    bool isAnimating() const;

    void draw(QPainter& painter, bool isWarning = false) const;
    int hitTest(int mx, int my) const;

private:
    int slots_[POOL_MAX];
    int count_;
    bool isAnimating_;
    int animProgress_;
    int emptySlotIndex_;
    QImage cardImages_[16];

    void compactLeft(int removedIndex);
    void loadCardIcons();
};

inline int CardPool::getSize() const { return count_; }
inline bool CardPool::isFull() const { return count_ >= POOL_MAX; }
inline bool CardPool::isAlmostFull() const { return count_ >= POOL_MAX - 1; }
inline bool CardPool::isEmpty() const { return count_ == 0; }
inline int CardPool::getCardId(int slotIndex) const {
    if (slotIndex < 0 || slotIndex >= POOL_MAX) return -1;
    return slots_[slotIndex];
}
inline bool CardPool::isAnimating() const { return isAnimating_; }

inline int CardPool::getSlotX(int slotIndex) const {
    return POOL_X + slotIndex * (CARD_W + SLOT_GAP);
}

inline int CardPool::getSlotY(int slotIndex) const {
    return POOL_Y;
}