/**
 * @file Card.h
 * @brief Card data structure
 */

#pragma once

#include "Common.h"
#include <vector>

// ============================================================================
// Card Structure
// ============================================================================
struct Card {
    int id;
    int layer;
    int pixelX, pixelY;
    int width;
    int height;
    CardShape shape;
    CoverageType coverage;
    bool eliminated;
    bool selected;
    CardFace face;

    // Solvability related fields
    bool isExposed;
    int uniqueId;

    // Frozen card fields
    bool isFrozen;
    int frozenGroupId;
    int gridX, gridY;

    Card();
    Card(int pid, int px, int py, CoverageType cov);

    Rect getRect() const;
    int getRight() const;
    int getBottom() const;
    bool hitTest(int px, int py) const;
    bool isCoveredBy(const Card& upper) const;
    bool isPointCoveredBy(const Card& upper, int testX, int testY) const;
    COLORREF getBrightnessColor(float factor) const;
    COLORREF getPatternColor() const;
};

// ============================================================================
// CardStack Structure
// ============================================================================
struct CardStack {
    std::vector<Card> cards;

    Card* getTopCard();
    const Card* getTopCard() const;
    int stackSize() const;
    bool empty() const;
    bool isFull() const;
    void pushCard(const Card& card);
    Card popCard();
    Card* getCardAt(int idx);
    const Card* getCardAt(int idx) const;
};