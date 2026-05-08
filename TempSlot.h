/**
 * @file TempSlot.h
 * @brief Temporary slot for storing cards when using CLEAR skill
 */

#pragma once

#include "Common.h"

class TempSlot {
public:
    static constexpr int SLOT_X = 1100;
    static constexpr int SLOT_W = 70;
    static constexpr int SLOT_H = 70;
    static constexpr int SLOT_GAP = 5;

    TempSlot();

    void init();
    void clear();
    bool isEmpty() const;
    int getSize() const;
    int getCapacity() const { return MAX_TEMP_SLOTS; }

    void addCard(int id);
    int getCardId(int index) const;
    void removeAt(int index);
    bool isVisible() const { return visible_; }
    void setVisible(bool v) { visible_ = v; }

    void draw(QPainter& painter);
    int hitTest(int mx, int my) const;

    int getTotalHeight() const;

private:
    static constexpr int MAX_TEMP_SLOTS = 7;
    int queue_[MAX_TEMP_SLOTS];
    int count_;
    bool visible_;
    QImage cardImages_[16];

    void loadCardIcons();
};

inline int TempSlot::getSize() const { return count_; }
inline bool TempSlot::isEmpty() const { return count_ == 0; }