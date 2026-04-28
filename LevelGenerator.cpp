#include "../header/LevelGenerator.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <queue>
#include <map>
#include <set>
#include <tuple>

namespace {
    constexpr int CARD = 70;
}

LevelGenerator::LevelGenerator() : patternCount_(0) {
    srand((unsigned)time(nullptr));
    for (int i = 0; i < PATTERN_COUNT; i++) {
        selectedPatterns_[i] = -1;
    }
}

void LevelGenerator::generate(std::vector<Card>& outPlayAreaCards,
    std::vector<int>& outPatternIds) {
    selectPatterns();
    std::vector<int> allPatterns;
    // 8*8 + 7*7 + 8*8 + 7*7 + 8*8 + 7*7 = 64+49+64+49+64+49 = 339
    generatePatternSequence(allPatterns, 339);

    outPlayAreaCards.clear();
    for (int i = 0; i < allPatterns.size(); i++) {
        Card card;
        card.id = allPatterns[i];
        card.layer = 0;
        card.pixelX = 0;
        card.pixelY = 0;
        card.width = CARD;
        card.height = CARD;
        card.eliminated = false;
        card.selected = false;
        card.face = FACE_FRONT;
        card.isExposed = true;
        card.uniqueId = i;
        outPlayAreaCards.push_back(card);
    }

    assignPlayAreaPositions(outPlayAreaCards);

    // Assign grid coordinates
    for (auto& card : outPlayAreaCards) {
        getGridCoords(card.layer, card.pixelX, card.pixelY, card.gridX, card.gridY);
    }

    // Select and assign frozen cards
    selectFrozenCards(outPlayAreaCards);
    assignFrozenGroupIds(outPlayAreaCards);

    outPatternIds.clear();
    for (int i = 0; i < patternCount_; i++) {
        outPatternIds.push_back(selectedPatterns_[i]);
    }
}

void LevelGenerator::selectPatterns() {
    patternCount_ = 12;
    std::vector<int> allPatternIndices;
    for (int i = 0; i < PATTERN_COUNT; i++) {
        allPatternIndices.push_back(i);
    }
    std::random_shuffle(allPatternIndices.begin(), allPatternIndices.end());
    for (int i = 0; i < patternCount_; i++) {
        selectedPatterns_[i] = allPatternIndices[i];
    }
}

void LevelGenerator::generatePatternSequence(std::vector<int>& patterns, int totalCount) {
    patterns.clear();
    // Pattern 1-5: 30 each, Pattern 6-12: 27 each
    // Total: 5*30 + 7*27 = 150 + 189 = 339

    for (int p = 0; p < 12; p++) {
        int count = (p < 5) ? 30 : 27;
        for (int i = 0; i < count; i++) {
            patterns.push_back(selectedPatterns_[p]);
        }
    }

    std::random_shuffle(patterns.begin(), patterns.end());
}

// 6 layers: 8x8, 7x7, 8x8, 7x7, 8x8, 7x7
// Odd layers (1,3,5) offset by 0.5 for 1/4 blocking
void LevelGenerator::assignPlayAreaPositions(std::vector<Card>& cards) {
    const int CARD = 70;
    const int GAP = 4;
    const int STEP = CARD + GAP;   // 74
    const int HALF = STEP / 2;     // 37

    const int WW = 1200;
    const int CX = WW / 2;  // 600

    // Layer config: {cols, rows, offset? (0=no, 1=yes)}
    // 8x8(64), 7x7(49), 8x8(64), 7x7(49), 8x8(64), 7x7(49) = 339
    const int layerConfig[6][3] = {
        {8, 8, 0},   // Layer 0: 8x8, no offset
        {7, 7, 1},   // Layer 1: 7x7, offset +0.5
        {8, 8, 0},   // Layer 2: 8x8, no offset
        {7, 7, 1},   // Layer 3: 7x7, offset +0.5
        {8, 8, 0},   // Layer 4: 8x8, no offset
        {7, 7, 1}    // Layer 5: 7x7, offset +0.5
    };

    // 8x8 grid centered: 7*STEP=518 pixels wide, from x=341 to 859
    const int baseCols = 8;
    const int baseRows = 8;
    const int baseX = CX - baseCols * STEP / 2;  // 320
    const int baseY = 30;  // Raised from negative value

    int idx = 0;

    for (int L = 0; L < 6 && idx < (int)cards.size(); L++) {
        int cols = layerConfig[L][0];
        int rows = layerConfig[L][1];
        int offset = layerConfig[L][2];

        int xOffset = (baseCols - cols) * STEP / 2;
        int yOffset = (baseRows - rows) * STEP / 2;

        // offset=1: 7x7卡中心对准8x8格点（卡四角交汇处）
        // 8x8格点在 baseX + c*STEP，卡中心在 baseX + c*STEP + CARD/2
        // 7x7卡角需在 baseX + c*STEP - CARD/2 才能让卡中心对齐格点
        if (offset) {
            xOffset = HALF;  // 居中
            yOffset = HALF;  // 居中
        }

        for (int r = 0; r < rows && idx < (int)cards.size(); r++) {
            for (int c = 0; c < cols && idx < (int)cards.size(); c++) {
                int px = baseX + xOffset + c * STEP;
                int py = baseY + yOffset + r * STEP;

                cards[idx].pixelX = px;
                cards[idx].pixelY = py;
                cards[idx].layer = L;
                cards[idx].isExposed = (L >= 1);
                idx++;
            }
        }
    }

    // Blind box (Layer 6)
    for (int i = 0; i < 12 && idx < (int)cards.size(); i++) {
        cards[idx].pixelX = 80;
        cards[idx].pixelY = 110;
        cards[idx].layer = 6;
        cards[idx].isExposed = true;
        idx++;
    }
    for (int i = 0; i < 12 && idx < (int)cards.size(); i++) {
        cards[idx].pixelX = WW - 150;
        cards[idx].pixelY = 110;
        cards[idx].layer = 6;
        cards[idx].isExposed = true;
        idx++;
    }

    // Side piles (Layer 7)
    int sideY = 640;
    for (int i = 0; i < 8 && idx < (int)cards.size(); i++) {
        int col = i % 4;
        int row = i / 4;
        cards[idx].pixelX = 100 + col * STEP;
        cards[idx].pixelY = sideY + row * STEP;
        cards[idx].layer = 7;
        cards[idx].isExposed = true;
        idx++;
    }
    for (int i = 0; i < 8 && idx < (int)cards.size(); i++) {
        int col = i % 4;
        int row = i / 4;
        cards[idx].pixelX = WW - 100 - CARD - (3 - col) * STEP;
        cards[idx].pixelY = sideY + row * STEP;
        cards[idx].layer = 7;
        cards[idx].isExposed = true;
        idx++;
    }
}

int LevelGenerator::getGridSize(int layer) const {
    return (layer % 2 == 0) ? 8 : 7;
}

void LevelGenerator::getGridCoords(int layer, int pixelX, int pixelY, int& outGridX, int& outGridY) const {
    const int STEP = 74;
    const int HALF = 37;
    const int baseX = 320;
    const int baseY = 30;

    bool is8x8 = (layer % 2 == 0);
    int offsetX = is8x8 ? 0 : HALF;
    int offsetY = is8x8 ? 0 : HALF;
    int gridSize = is8x8 ? 8 : 7;

    outGridX = (pixelX - baseX - offsetX) / STEP;
    outGridY = (pixelY - baseY - offsetY) / STEP;

    if (outGridX < 0) outGridX = 0;
    if (outGridX > gridSize - 1) outGridX = gridSize - 1;
    if (outGridY < 0) outGridY = 0;
    if (outGridY > gridSize - 1) outGridY = gridSize - 1;
}

void LevelGenerator::selectFrozenCards(std::vector<Card>& cards) {
    for (int layer = 0; layer < FROZEN_LAYER_COUNT; layer++) {
        std::vector<int> indicesInLayer;

        for (int i = 0; i < (int)cards.size(); i++) {
            if (cards[i].layer == layer) {
                indicesInLayer.push_back(i);
            }
        }

        std::random_shuffle(indicesInLayer.begin(), indicesInLayer.end());
        int frozenCount = indicesInLayer.size() < (size_t)FROZEN_CARDS_PER_LAYER ?
                          (int)indicesInLayer.size() : FROZEN_CARDS_PER_LAYER;

        for (int i = 0; i < frozenCount; i++) {
            cards[indicesInLayer[i]].isFrozen = true;
            cards[indicesInLayer[i]].frozenGroupId = -1;
        }
    }
}

void LevelGenerator::assignFrozenGroupIds(std::vector<Card>& cards) {
    std::map<std::tuple<int, int, int>, int> cardLookup;

    for (int i = 0; i < (int)cards.size(); i++) {
        if (cards[i].isFrozen) {
            auto key = std::make_tuple(cards[i].layer, cards[i].gridX, cards[i].gridY);
            cardLookup[key] = i;
        }
    }

    int nextGroupId = 0;
    std::set<int> visited;

    for (int i = 0; i < (int)cards.size(); i++) {
        if (!cards[i].isFrozen || visited.count(i) > 0) continue;

        std::queue<int> bfs;
        bfs.push(i);
        visited.insert(i);

        while (!bfs.empty()) {
            int current = bfs.front();
            bfs.pop();
            cards[current].frozenGroupId = nextGroupId;

            const Card& currCard = cards[current];

            for (int dir = 0; dir < 8; dir++) {
                int nx = currCard.gridX + ADJACENT_OFFSETS[dir][0];
                int ny = currCard.gridY + ADJACENT_OFFSETS[dir][1];
                auto neighborKey = std::make_tuple(currCard.layer, nx, ny);

                if (cardLookup.count(neighborKey) > 0) {
                    int neighborIdx = cardLookup[neighborKey];
                    if (visited.count(neighborIdx) == 0) {
                        visited.insert(neighborIdx);
                        bfs.push(neighborIdx);
                    }
                }
            }
        }

        nextGroupId++;
    }
}