/**
 * @file BlindCard.h
 * @brief Blind card area management
 */

#pragma once

#include "Card.h"
#include <vector>

class BlindCardArea {
public:
    static constexpr int AREA_X = 900;
    static constexpr int AREA_Y = 600;
    static constexpr int CARD_W = 60;
    static constexpr int CARD_H = 80;
    static constexpr int CARD_GAP = 5;
    static constexpr int CARDS_PER_ROW = 10;

    BlindCardArea();

    void init(const int* cardIds, int count);
    int getTotalCount() const;
    int getRemainingCount() const;
    bool isEmpty() const;
    bool hasCards() const;

    Card* getTopCard();
    const Card* getTopCard() const;
    Card* flipTopCard();

    void draw(QPainter& painter) const;
    bool hitTestTopCard(int mx, int my) const;

private:
    std::vector<Card> cards_;
};

inline int BlindCardArea::getTotalCount() const { return BLIND_CARD_COUNT; }
inline int BlindCardArea::getRemainingCount() const { return static_cast<int>(cards_.size()); }
inline bool BlindCardArea::isEmpty() const { return cards_.empty(); }
inline bool BlindCardArea::hasCards() const { return !isEmpty(); }