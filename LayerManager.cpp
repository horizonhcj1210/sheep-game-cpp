/**
 * @file LayerManager.cpp
 * @brief Layer manager implementation
 */

#include "../header/LayerManager.h"
#include "../header/Animator.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <cmath>

LayerManager::LayerManager() : shuffleAnimating_(false) {
    for (int i = 0; i < LAYER_COUNT; i++) {
        layers_[i].clear();
    }
}

void LayerManager::init() {
    for (int i = 0; i < LAYER_COUNT; i++) {
        layers_[i].clear();
    }
}

void LayerManager::addCard(int layer, const Card& card) {
    if (layer < 0 || layer >= LAYER_COUNT) return;

    Card copy = card;
    copy.layer = layer;

    layers_[layer].push_back(CardStack());
    layers_[layer].back().pushCard(copy);
}

void LayerManager::addCards(int layer, const Card* cards, int count) {
    for (int i = 0; i < count; i++) {
        addCard(layer, cards[i]);
    }
}

const std::vector<CardStack>& LayerManager::getLayer(int layer) const {
    static std::vector<CardStack> empty;
    if (layer < 0 || layer >= LAYER_COUNT) return empty;
    return layers_[layer];
}

int LayerManager::getLayerRemainingCount(int layer) const {
    if (layer < 0 || layer >= LAYER_COUNT) return 0;
    int count = 0;
    for (const auto& stack : layers_[layer]) {
        for (const auto& card : stack.cards) {
            if (!card.eliminated) count++;
        }
    }
    return count;
}

Card* LayerManager::hitTest(int px, int py) {
    for (int l = LAYER_COUNT - 1; l >= 0; l--) {
        for (auto& stack : layers_[l]) {
            Card* top = stack.getTopCard();
            if (!top) continue;
            if (top->eliminated) continue;
            if (top->face == FACE_BACK) continue;

            if (px >= top->pixelX && px <= top->getRight() &&
                py >= top->pixelY && py <= top->getBottom()) {
                if (canCardBeClicked(top)) {
                    return top;
                }
            }
        }
    }
    return nullptr;
}

bool LayerManager::isCardCovered(const Card* card) const {
    if (card->eliminated) return true;

    for (int l = card->layer + 1; l < LAYER_COUNT; l++) {
        for (const auto& stack : layers_[l]) {
            const Card* upper = stack.getTopCard();
            if (!upper) continue;
            if (upper->eliminated) continue;

            if (card->isCoveredBy(*upper)) {
                return true;
            }
        }
    }
    return false;
}

bool LayerManager::canCardBeClicked(const Card* card) const {
    if (card->eliminated) return false;
    if (card->face == FACE_BACK) return false;
    if (card->isFrozen) return false;

    for (const auto& stack : layers_[card->layer]) {
        const Card* top = stack.getTopCard();
        if (top == card) {
            return !isCardCovered(card);
        }
    }
    return false;
}

void LayerManager::eliminateCard(Card* card) {
    if (!card) return;
    card->eliminated = true;
    card->selected = false;
}

int LayerManager::getCardLayer(const Card* card) const {
    for (int l = 0; l < LAYER_COUNT; l++) {
        for (const auto& stack : layers_[l]) {
            for (const auto& c : stack.cards) {
                if (&c == card) {
                    return l;
                }
            }
        }
    }
    return -1;
}

void LayerManager::shuffle() {
    // Collect all remaining cards and their positions
    struct CardPos {
        Card* card;
        int pixelX;
        int pixelY;
    };
    std::vector<CardPos> remainingCards;

    for (int l = 0; l < LAYER_COUNT; l++) {
        for (auto& stack : layers_[l]) {
            for (auto& card : stack.cards) {
                if (!card.eliminated) {
                    remainingCards.push_back({&card, card.pixelX, card.pixelY});
                }
            }
        }
    }

    if (remainingCards.size() < 2) return;

    // Collect all IDs and shuffle them
    std::vector<int> ids;
    for (auto& cp : remainingCards) {
        ids.push_back(cp.card->id);
    }

    std::srand(static_cast<unsigned>(std::time(nullptr)));
    std::random_shuffle(ids.begin(), ids.end());

    // Reassign shuffled IDs to the positions
    for (size_t i = 0; i < remainingCards.size(); i++) {
        remainingCards[i].card->id = ids[i];
    }
}

void LayerManager::startShuffleWithAnim(Animator& animator) {
    struct CardPos {
        Card* card;
        int pixelX;
        int pixelY;
    };
    std::vector<CardPos> remainingCards;

    for (int l = 0; l < LAYER_COUNT; l++) {
        for (auto& stack : layers_[l]) {
            for (auto& card : stack.cards) {
                if (!card.eliminated) {
                    remainingCards.push_back({&card, card.pixelX, card.pixelY});
                }
            }
        }
    }

    if (remainingCards.size() < 2) return;

    // Collect all IDs and shuffle them
    std::vector<int> ids;
    for (auto& cp : remainingCards) {
        ids.push_back(cp.card->id);
    }
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    std::random_shuffle(ids.begin(), ids.end());

    // Start shuffle animation with OLD positions but showing shuffled cards
    // Animation will show cards at their current positions with new (shuffled) IDs
    std::vector<int> xs, ys, cardIds;
    for (size_t i = 0; i < remainingCards.size(); i++) {
        xs.push_back(remainingCards[i].pixelX);
        ys.push_back(remainingCards[i].pixelY);
        cardIds.push_back(ids[i]);  // Show shuffled ID during animation
    }
    animator.startShuffleAnim(xs, ys, cardIds);
    shuffleAnimating_ = true;

    // Actually update the card IDs to the shuffled values
    for (size_t i = 0; i < remainingCards.size(); i++) {
        remainingCards[i].card->id = ids[i];
    }
}

bool LayerManager::isShuffleAnimating() const {
    return shuffleAnimating_;
}

Card* LayerManager::getRandomAvailablePosition() {
    // Find an eliminated card position to restore to
    for (int l = 0; l < LAYER_COUNT; l++) {
        for (auto& stack : layers_[l]) {
            for (auto& card : stack.cards) {
                if (card.eliminated) {
                    return &card;
                }
            }
        }
    }
    return nullptr;
}

bool LayerManager::hasClickableCards() const {
    for (int l = 0; l < LAYER_COUNT; l++) {
        for (const auto& stack : layers_[l]) {
            const Card* top = stack.getTopCard();
            if (top && !top->eliminated && top->face == FACE_FRONT) {
                bool covered = false;
                for (int ul = l + 1; ul < LAYER_COUNT; ul++) {
                    for (const auto& upperStack : layers_[ul]) {
                        const Card* upper = upperStack.getTopCard();
                        if (upper && !upper->eliminated) {
                            if (top->isCoveredBy(*upper)) {
                                covered = true;
                                break;
                            }
                        }
                    }
                    if (covered) break;
                }
                if (!covered) return true;
            }
        }
    }
    return false;
}

void LayerManager::draw(bool isFlashingWarning, bool hideCards) const {
    (void)isFlashingWarning;
    if (hideCards) return;

    for (int l = 0; l < LAYER_COUNT; l++) {
        for (const auto& stack : layers_[l]) {
            for (const auto& card : stack.cards) {
                if (card.eliminated) continue;

                bool covered = false;
                for (int ul = l + 1; ul < LAYER_COUNT; ul++) {
                    for (const auto& upperStack : layers_[ul]) {
                        const Card* upper = upperStack.getTopCard();
                        if (upper && !upper->eliminated) {
                            if (card.isCoveredBy(*upper)) {
                                covered = true;
                                break;
                            }
                        }
                    }
                    if (covered) break;
                }

                COLORREF fillColor;
                if (card.face == FACE_BACK) {
                    fillColor = RGB(180, 180, 180);
                } else if (covered) {
                    fillColor = card.getBrightnessColor(BRIGHTNESS_COVERED);
                } else {
                    fillColor = card.getPatternColor();
                }

                setfillcolor(fillColor);
                solidrectangle(card.pixelX, card.pixelY,
                              card.pixelX + card.width, card.pixelY + card.height);

                if (card.face == FACE_FRONT) {
                    setbkmode(OPAQUE);
                    settextstyle(30, 0, L"Arial");
                    setbkcolor(fillColor);
                    setcolor(WHITE);
                    wchar_t txt[4];
                    swprintf_s(txt, L"%d", card.id + 1);
                    outtextxy(card.pixelX + card.width / 2 - 12,
                             card.pixelY + card.height / 2 - 15, txt);
                }

                setlinecolor(covered ? RGB(80, 80, 80) : RGB(50, 50, 50));
                setlinestyle(PS_SOLID, 1);
                rectangle(card.pixelX, card.pixelY,
                          card.pixelX + card.width, card.pixelY + card.height);

                if (card.selected) {
                    setlinecolor(SELECTED_BORDER_COLOR);
                    setlinestyle(PS_SOLID, SELECTED_BORDER_WIDTH);
                    rectangle(card.pixelX - 2, card.pixelY - 2,
                              card.pixelX + card.width + 2, card.pixelY + card.height + 2);
                    setlinestyle(PS_SOLID, 1);
                    setlinecolor(covered ? RGB(80, 80, 80) : RGB(50, 50, 50));
                }

                if (card.isFrozen) {
                    int px = card.pixelX;
                    int py = card.pixelY;
                    int pw = card.width;
                    int ph = card.height;

                    setlinecolor(ICE_EDGE_COLOR);
                    setlinestyle(PS_SOLID, 3);
                    rectangle(px - 2, py - 2, px + pw + 2, py + ph + 2);

                    setlinestyle(PS_SOLID, 1);

                    setlinecolor(RGB(180, 220, 255));
                    line(px + 5, py + 5, px + 20, py + 5);
                    line(px + 5, py + 5, px + 5, py + 20);

                    line(px + pw - 5, py + 5, px + pw - 20, py + 5);
                    line(px + pw - 5, py + 5, px + pw - 5, py + 20);

                    line(px + 5, py + ph - 5, px + 20, py + ph - 5);
                    line(px + 5, py + ph - 5, px + 5, py + ph - 20);

                    line(px + pw - 5, py + ph - 5, px + pw - 20, py + ph - 5);
                    line(px + pw - 5, py + ph - 5, px + pw - 5, py + ph - 20);

                    setlinecolor(RGB(200, 230, 255));
                    line(px + 8, py + 8, px + pw / 2, py + ph / 2);
                    line(px + pw - 8, py + 8, px + pw / 2, py + ph / 2);
                    line(px + 8, py + ph - 8, px + pw / 2, py + ph / 2);
                    line(px + pw - 8, py + ph - 8, px + pw / 2, py + ph / 2);

                    int cx = px + pw / 2;
                    int cy = py + ph / 2;
                    int r1 = 12;
                    int r2 = 6;

                    setlinecolor(RGB(220, 240, 255));
                    setlinestyle(PS_SOLID, 2);
                    circle(cx, cy, r1);
                    circle(cx, cy, r2);

                    for (int a = 0; a < 6; a++) {
                        float angle = a * 3.14159f / 3.0f;
                        int x1 = cx + (int)(r1 * cosf(angle));
                        int y1 = cy + (int)(r1 * sinf(angle));
                        int x2 = cx + (int)(r2 * cosf(angle));
                        int y2 = cy + (int)(r2 * sinf(angle));
                        setlinecolor(RGB(200, 230, 255));
                        line(x1, y1, x2, y2);

                        int x3 = cx + (int)((r1 + 4) * cosf(angle));
                        int y3 = cy + (int)((r1 + 4) * sinf(angle));
                        int x4 = cx + (int)((r1 - 4) * cosf(angle));
                        int y4 = cy + (int)((r1 - 4) * sinf(angle));
                        line(x3, y3, x4, y4);
                    }

                    setfillcolor(RGB(220, 240, 255));
                    for (int i = 0; i < 6; i++) {
                        float angle = i * 3.14159f / 3.0f;
                        int bx = cx + (int)(r1 * cosf(angle));
                        int by = cy + (int)(r1 * sinf(angle));
                        solidrectangle(bx - 2, by - 2, bx + 2, by + 2);
                    }

                    setlinestyle(PS_SOLID, 1);
                    setlinecolor(covered ? RGB(80, 80, 80) : RGB(50, 50, 50));
                }
            }
        }
    }
}

bool LayerManager::cardsIntersect(const Card& a, const Card& b) const {
    Rect ra = a.getRect();
    Rect rb = b.getRect();
    return ra.intersects(rb);
}

int LayerManager::getGridSize(int layer) const {
    return (layer % 2 == 0) ? 8 : 7;
}

bool LayerManager::isValidGridPos(int layer, int gridX, int gridY) const {
    int gridSize = getGridSize(layer);
    return gridX >= 0 && gridX < gridSize && gridY >= 0 && gridY < gridSize;
}

bool LayerManager::isCardFrozen(const Card* card) const {
    return card->isFrozen;
}

std::set<int> LayerManager::getFrozenGroupsInLayer(int layer) const {
    std::set<int> groups;
    for (const auto& stack : layers_[layer]) {
        for (const auto& card : stack.cards) {
            if (card.isFrozen && card.frozenGroupId >= 0) {
                groups.insert(card.frozenGroupId);
            }
        }
    }
    return groups;
}

bool LayerManager::canGroupUnfreeze(int layer, int groupId) const {
    for (const auto& stack : layers_[layer]) {
        for (const auto& card : stack.cards) {
            if (!card.isFrozen || card.frozenGroupId != groupId) continue;

            int gx = card.gridX;
            int gy = card.gridY;

            for (int dir = 0; dir < 8; dir++) {
                int nx = gx + ADJACENT_OFFSETS[dir][0];
                int ny = gy + ADJACENT_OFFSETS[dir][1];

                if (!isValidGridPos(layer, nx, ny)) {
                    continue;
                }

                bool foundCard = false;
                for (const auto& checkStack : layers_[layer]) {
                    for (const auto& neighbor : checkStack.cards) {
                        if (neighbor.gridX == nx && neighbor.gridY == ny && !neighbor.eliminated) {
                            foundCard = true;
                            if (!neighbor.isFrozen) {
                                return false;
                            }
                            break;
                        }
                    }
                    if (foundCard) break;
                }
            }
        }
    }
    return true;
}

void LayerManager::unfreezeGroup(int layer, int groupId) {
    for (auto& stack : layers_[layer]) {
        for (auto& card : stack.cards) {
            if (card.isFrozen && card.frozenGroupId == groupId) {
                card.isFrozen = false;
            }
        }
    }
}

bool LayerManager::checkAndUnfreezeGroups(Animator* animator) {
    bool anyUnfrozen = false;

    for (int layer = 0; layer < FROZEN_LAYER_COUNT; layer++) {
        std::set<int> groupsToUnfreeze;

        std::set<int> frozenGroups = getFrozenGroupsInLayer(layer);
        for (int groupId : frozenGroups) {
            if (canGroupUnfreeze(layer, groupId)) {
                groupsToUnfreeze.insert(groupId);
            }
        }

        for (int groupId : groupsToUnfreeze) {
            for (auto& stack : layers_[layer]) {
                for (auto& card : stack.cards) {
                    if (card.isFrozen && card.frozenGroupId == groupId) {
                        if (animator) {
                            animator->startIceShatter(card.pixelX, card.pixelY);
                        }
                    }
                }
            }
            unfreezeGroup(layer, groupId);
            anyUnfrozen = true;
        }
    }

    return anyUnfrozen;
}