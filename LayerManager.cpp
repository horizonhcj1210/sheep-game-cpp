/**
 * @file LayerManager.cpp
 * @brief Layer manager implementation
 */

#include "../header/LayerManager.h"
#include "../header/Animator.h"
#include <QCoreApplication>
#include <QDir>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <cmath>

LayerManager::LayerManager() : shuffleAnimating_(false), hoveredCard_(nullptr) {
    for (int i = 0; i < LAYER_COUNT; i++) {
        layers_[i].clear();
    }
    for (int i = 0; i < 16; i++) {
        cardIcons_[i] = QPixmap();
    }
    loadCardIcons();
}

void LayerManager::loadCardIcons() {
    // Direct path to card icons folder - use backslash for Windows
    QString basePath = "C:\\Users\\Chunjie Hao\\source\\repos\\sheep\\sheep\\card_icons";
    for (int i = 0; i < 16; i++) {
        QString path = basePath + "\\card_" + QString::number(i + 1) + ".png";
        QPixmap pixmap(path);
        if (!pixmap.isNull()) {
            cardIcons_[i] = pixmap;
            cardImages_[i] = pixmap.toImage();  // Also load as QImage for reliable rendering
        }
    }

    // Debug: check loading
    qDebug() << "Icon path:" << basePath;
    qDebug() << "card_1 exists:" << QFileInfo::exists(basePath + "\\card_1.png");
    qDebug() << "card_16 exists:" << QFileInfo::exists(basePath + "\\card_16.png");
    qDebug() << "cardImages_[0] null?" << cardImages_[0].isNull();
    qDebug() << "cardImages_[15] null?" << cardImages_[15].isNull();
}

void LayerManager::init() {
    for (int i = 0; i < LAYER_COUNT; i++) {
        layers_[i].clear();
    }
    loadCardIcons();
}

void LayerManager::setHoveredCard(Card* card) {
    hoveredCard_ = card;
}

void LayerManager::clearHoveredCard() {
    hoveredCard_ = nullptr;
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

Card* LayerManager::hitTestIgnoreFrozen(int px, int py) {
    for (int l = LAYER_COUNT - 1; l >= 0; l--) {
        for (auto& stack : layers_[l]) {
            Card* top = stack.getTopCard();
            if (!top) continue;
            if (top->eliminated) continue;
            if (top->face == FACE_BACK) continue;

            if (px >= top->pixelX && px <= top->getRight() &&
                py >= top->pixelY && py <= top->getBottom()) {
                // Skip frozen check for unfreeze mode
                bool covered = isCardCovered(top);
                if (!covered) {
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

    // Build mapping: original card index -> shuffled index
    // Each card will move from its old position to a new position
    // The card at remainingCards[i] will get the ID from ids[i]
    // And will visually move to the position of the card that ID came from

    // Create position-to-index mapping after shuffle
    std::vector<std::pair<int, int>> originalPositions; // (pixelX, pixelY)
    for (size_t i = 0; i < remainingCards.size(); i++) {
        originalPositions.push_back({remainingCards[i].pixelX, remainingCards[i].pixelY});
    }

    // Animation shows cards moving from OLD positions to NEW positions
    // Card at position i will move to where position i's ID went
    std::vector<int> startXs, startYs, endXs, endYs, cardIds;

    // Create shuffled order - which original position each new position comes from
    std::vector<int> shuffleOrder(remainingCards.size());
    for (size_t i = 0; i < remainingCards.size(); i++) {
        shuffleOrder[i] = i;
    }
    std::random_shuffle(shuffleOrder.begin(), shuffleOrder.end());

    // For each card, it starts at its original position
    // and ends at the position where the shuffled ID slot is
    for (size_t i = 0; i < remainingCards.size(); i++) {
        // Card i starts at its original position
        startXs.push_back(remainingCards[i].pixelX);
        startYs.push_back(remainingCards[i].pixelY);
        // Card i has the shuffled ID
        cardIds.push_back(ids[i]);
    }

    // Build end positions - where each card should fly to
    // After shuffle, the card that had index i now has ID ids[i]
    // But visually we want it to fly to a different position to show the shuffle
    // Actually simpler: just pass all start positions, animation will handle the transition

    // For the vortex effect, we need the TARGET positions after shuffle
    // After IDs are shuffled, cards are rearranged
    // Let's use a simple approach: swap positions for visualization
    std::vector<int> endPositionsX = startXs;
    std::vector<int> endPositionsY = startYs;

    // Shuffle the end positions too to show visible swap
    std::vector<int> posIndices(remainingCards.size());
    for (size_t i = 0; i < remainingCards.size(); i++) posIndices[i] = i;
    std::random_shuffle(posIndices.begin(), posIndices.end());
    std::vector<int> shuffledEndXs, shuffledEndYs;
    for (size_t i = 0; i < remainingCards.size(); i++) {
        shuffledEndXs.push_back(startXs[posIndices[i]]);
        shuffledEndYs.push_back(startYs[posIndices[i]]);
    }

    // Start animation with start positions, set targets after
    animator.startShuffleAnim(startXs, startYs, cardIds);
    animator.setShuffleTargets(shuffledEndXs, shuffledEndYs);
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

void LayerManager::draw(QPainter& painter, bool isFlashingWarning, bool hideCards) const {
    (void)isFlashingWarning;
    if (hideCards) return;

    EasyXWrapper ex(const_cast<QPainter*>(&painter));

    // Get current time for animations
     quint64 currentTime = getCurrentTick();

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

                COLORREF baseColor;
                if (card.face == FACE_BACK) {
                    baseColor = RGB(180, 180, 180);
                } else if (covered) {
                    baseColor = card.getBrightnessColor(BRIGHTNESS_COVERED);
                } else {
                    baseColor = card.getPatternColor();
                }

                int r = GetRValue(baseColor);
                int g = GetGValue(baseColor);
                int b = GetBValue(baseColor);

                // Calculate hover elevation
                bool isHovered = (hoveredCard_ == &card);
                int hoverOffset = isHovered ? -3 : 0;
                int shadowOffset = isHovered ? 2 : 4;

                // === CARD WITH BLACK BORDER (ROUNDED) ===
                int cardX = card.pixelX;
                int cardY = card.pixelY;
                int w = card.width > 0 ? card.width : 80;
                int h = card.height > 0 ? card.height : 80;
                int radius = 8;  // Corner radius

                // Draw rounded card image
                if (card.id >= 0 && card.id < 16 && !cardImages_[card.id].isNull()) {
                    QRect iconRect(cardX, cardY, w, h);
                    painter.drawImage(iconRect, cardImages_[card.id]);
                }

                // Covered cards: add dark overlay to distinguish
                if (covered) {
                    painter.fillRect(cardX, cardY, w, h, QColor(0, 0, 0, 100));
                }

                // Black rounded border
                painter.setPen(QPen(Qt::black, 3));
                painter.setBrush(Qt::NoBrush);
                painter.drawRoundedRect(cardX, cardY, w, h, radius, radius);

                // === FROZEN CARD OVERLAY ===
                if (card.isFrozen) {
                    drawIceEffect(painter, card, cardX, cardY, currentTime);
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

bool LayerManager::checkAndUnfreezeGroupsWithAnim(Animator* animator) {
    if (!animator) return checkAndUnfreezeGroups(nullptr);

    bool anyUnfrozen = false;
    std::vector<std::tuple<int, int, int, int, int>> cardsToCrack;

    for (int layer = 0; layer < FROZEN_LAYER_COUNT; layer++) {
        std::set<int> groupsToUnfreeze;

        std::set<int> frozenGroups = getFrozenGroupsInLayer(layer);
        for (int groupId : frozenGroups) {
            if (canGroupUnfreeze(layer, groupId)) {
                groupsToUnfreeze.insert(groupId);
            }
        }

        for (int groupId : groupsToUnfreeze) {
            // Collect cards in this group for crack animation
            for (auto& stack : layers_[layer]) {
                for (auto& card : stack.cards) {
                    if (card.isFrozen && card.frozenGroupId == groupId) {
                        cardsToCrack.push_back(std::make_tuple(
                            card.pixelX, card.pixelY, card.width, card.height, card.id));
                    }
                }
            }
            unfreezeGroup(layer, groupId);
            anyUnfrozen = true;
        }
    }

    // Start group crack animation if there are cards to crack
    if (!cardsToCrack.empty()) {
        animator->startIceCrackGroup(cardsToCrack);
    }

    return anyUnfrozen;
}
void LayerManager::drawIceEffect(QPainter& painter, const Card& card,
                                 int cardX, int cardY, quint64 currentTime) const {
    int pw = card.width;
    int ph = card.height;

    // === 1. FULL CARD ICE BLUE TINT (semi-transparent blue overlay) ===
    painter.fillRect(cardX, cardY, pw, ph, QColor(100, 180, 255, 80));

    // === 2. THICK GLOWING ICE BORDER (multiple layers) ===
    float glowPulse = (sinf(currentTime * 0.005f) + 1.0f) * 0.5f;
    // Outer glow (largest, most transparent)
    painter.setPen(QPen(QColor(150, 220, 255, 50 + glowPulse * 30), 6));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(cardX - 4, cardY - 4, pw + 8, ph + 8, 10, 10);

    // Middle glow
    painter.setPen(QPen(QColor(180, 235, 255, 100 + glowPulse * 50), 4));
    painter.drawRoundedRect(cardX - 2, cardY - 2, pw + 4, ph + 4, 9, 9);

    // Inner solid ice border
    painter.setPen(QPen(QColor(200, 240, 255, 200), 3));
    painter.drawRoundedRect(cardX, cardY, pw, ph, 8, 8);

    // === 3. FROST SPOTS scattered on card ===
    painter.setBrush(QColor(220, 240, 255, 180));
    painter.setPen(Qt::NoPen);
    // Scattered frost dots
    painter.drawEllipse(QPointF(cardX + pw * 0.2f, cardY + ph * 0.3f), 4, 4);
    painter.drawEllipse(QPointF(cardX + pw * 0.8f, cardY + ph * 0.3f), 4, 4);
    painter.drawEllipse(QPointF(cardX + pw * 0.3f, cardY + ph * 0.7f), 3, 3);
    painter.drawEllipse(QPointF(cardX + pw * 0.7f, cardY + ph * 0.7f), 3, 3);
}
