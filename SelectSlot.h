/**
 * @file SelectSlot.h
 * @brief Select slot management - simple queue with auto-match elimination
 */

#pragma once

#include "Common.h"
#include <QPixmap>
#include <QImage>

class SelectSlot {
public:
    static constexpr int QUEUE_X = 355;
    static constexpr int QUEUE_Y = 650;
    static constexpr int CARD_W = 70;
    static constexpr int CARD_H = 70;
    static constexpr int TOTAL_W = CARD_W * 7;
    static constexpr int TOTAL_H = CARD_H;
    static constexpr int QUEUE_SLOTS = SELECT_QUEUE_SIZE;

    SelectSlot();

    void init();
    int getSize() const;
    bool isEmpty() const;
    bool isFull() const;

    void addCard(int id);
    int getCardId(int index) const;
    void removeAt(int index);
    void clear();

    void draw(QPainter& painter);
    int hitTest(int mx, int my) const;

private:
    int queue_[SELECT_QUEUE_SIZE];
    int count_;
    QImage cardImages_[16];  // Pre-loaded card icon images
    void loadCardIcons();
};

inline int SelectSlot::getSize() const { return count_; }
inline bool SelectSlot::isEmpty() const { return count_ == 0; }
inline bool SelectSlot::isFull() const { return count_ >= SELECT_QUEUE_SIZE; }

inline int SelectSlot::getCardId(int index) const {
    if (index < 0 || index >= count_) return -1;
    return queue_[index];
}