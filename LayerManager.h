/**
 * @file LayerManager.h
 * @brief Layer manager for card layers
 */

#pragma once

#include "Card.h"
#include <vector>
#include <set>
#include <QPixmap>

class Animator;

class LayerManager {
public:
    LayerManager();

    void init();
    void addCard(int layer, const Card& card);
    void addCards(int layer, const Card* cards, int count);

    const std::vector<CardStack>& getLayer(int layer) const;
    int getStackCount(int layer) const;
    int getTotalCardCount() const;
    int getRemainingCardCount() const;
    int getLayerRemainingCount(int layer) const;

    Card* hitTest(int px, int py);
    Card* hitTestIgnoreFrozen(int px, int py);  // For unfreeze mode
    bool isCardCovered(const Card* card) const;
    bool canCardBeClicked(const Card* card) const;

    void eliminateCard(Card* card);
    int getCardLayer(const Card* card) const;

    void shuffle();
    void startShuffleWithAnim(Animator& animator);
    Card* getRandomAvailablePosition();
    bool isShuffleAnimating() const;
    bool hasClickableCards() const;

    bool isCardFrozen(const Card* card) const;
    bool checkAndUnfreezeGroups(Animator* animator);
    bool checkAndUnfreezeGroupsWithAnim(Animator* animator);

    void draw(QPainter& painter, bool isFlashingWarning = false, bool hideCards = false) const;

void setHoveredCard(Card* card);
void clearHoveredCard();
Card* getHoveredCard() const { return hoveredCard_; }

private:
    static constexpr int ADJACENT_OFFSETS[8][2] = {
        {-1, -1}, {0, -1}, {1, -1},
        {-1,  0},          {1,  0},
        {-1,  1}, {0,  1}, {1,  1}
    };

    int getGridSize(int layer) const;
    bool isValidGridPos(int layer, int gridX, int gridY) const;
    std::set<int> getFrozenGroupsInLayer(int layer) const;
    bool canGroupUnfreeze(int layer, int groupId) const;
    void unfreezeGroup(int layer, int groupId);

    std::vector<CardStack> layers_[LAYER_COUNT];
    bool cardsIntersect(const Card& a, const Card& b) const;
    Card* getCardAt(int layer, int stackIdx, int cardIdx);
    bool shuffleAnimating_;
    mutable Card* hoveredCard_;
    QPixmap cardIcons_[16];  // Pre-loaded card icon images
    QImage cardImages_[16];  // Pre-loaded card icon images as QImage for reliable rendering

    void drawIceEffect(QPainter& painter, const Card& card, int cardX, int cardY, quint64 currentTime) const;
    void loadCardIcons();  // Load card icon images from files
};

inline int LayerManager::getTotalCardCount() const {
    int total = 0;
    for (int l = 0; l < LAYER_COUNT; l++) {
        for (const auto& stack : layers_[l]) {
            total += stack.stackSize();
        }
    }
    return total;
}

inline int LayerManager::getRemainingCardCount() const {
    int remaining = 0;
    for (int l = 0; l < LAYER_COUNT; l++) {
        for (const auto& stack : layers_[l]) {
            for (const auto& card : stack.cards) {
                if (!card.eliminated) remaining++;
            }
        }
    }
    return remaining;
}

inline int LayerManager::getStackCount(int layer) const {
    return static_cast<int>(layers_[layer].size());
}
