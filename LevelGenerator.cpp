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
    const int CARD = 70;        // 卡牌尺寸70像素
    const int GAP = 4;           // 卡牌间距4像素
    const int STEP = CARD + GAP; // 74，一个卡位占74像素
    const int HALF = STEP / 2;   // 37，半个卡位（用于偏移）

    const int WW = 1200;        // 窗口宽度
    const int CX = WW / 2;      // 600，窗口中心X坐标

    // 图层配置：{列数, 行数, 是否偏移0.5格}
    // 8×8无偏移，7×7偏移0.5格实现1/4遮挡
    const int layerConfig[6][3] = {
        {8, 8, 0},   // Layer 0: 8×8，无偏移
        {7, 7, 1},   // Layer 1: 7×7，偏移0.5格 ← 核心设计
        {8, 8, 0},   // Layer 2: 8×8，无偏移
        {7, 7, 1},   // Layer 3: 7×7，偏移0.5格
        {8, 8, 0},   // Layer 4: 8×8，无偏移
        {7, 7, 1}    // Layer 5: 7×7，偏移0.5格
    };

    // 8×8网格起始坐标（居中计算）
    const int baseCols = 8;
    const int baseRows = 8;
    const int baseX = CX - baseCols * STEP / 2;  // 320
    const int baseY = 30;  // Y起始坐标

    int idx = 0;

    for (int L = 0; L < 6 && idx < (int)cards.size(); L++) {
        int cols = layerConfig[L][0];
        int rows = layerConfig[L][1];
        int offset = layerConfig[L][2];  // 0=无偏移，1=偏移0.5格

        int xOffset = (baseCols - cols) * STEP / 2;
        int yOffset = (baseRows - rows) * STEP / 2;

        // ========== 核心1/4遮挡算法 ==========
        // 7×7层偏移37像素，使卡四角对准下层8×8的格点
        // 这样每个角只挡住下层卡片的1/4，玩家能看到三個角
        if (offset) {
            xOffset = HALF;  // 37像素
            yOffset = HALF;  // 37像素
        }

        for (int r = 0; r < rows && idx < (int)cards.size(); r++) {
            for (int c = 0; c < cols && idx < (int)cards.size(); c++) {
                int px = baseX + xOffset + c * STEP;
                int py = baseY + yOffset + r * STEP;

                cards[idx].pixelX = px;
                cards[idx].pixelY = py;
                cards[idx].layer = L;
                cards[idx].isExposed = (L >= 1);  // L>=1初始可点击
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

// 每层随机选择FROZEN_CARDS_PER_LAYER张卡牌进行冰冻
void LevelGenerator::selectFrozenCards(std::vector<Card>& cards) {
    for (int layer = 0; layer < FROZEN_LAYER_COUNT; layer++) {
        std::vector<int> indicesInLayer;

        // 收集该层所有卡牌的索引
        for (int i = 0; i < (int)cards.size(); i++) {
            if (cards[i].layer == layer) {
                indicesInLayer.push_back(i);
            }
        }

        // Fisher-Yates洗牌算法打乱索引顺序
        std::random_shuffle(indicesInLayer.begin(), indicesInLayer.end());

        // 取前N个作为冰冻卡（FROZEN_CARDS_PER_LAYER=8）
        int frozenCount = indicesInLayer.size() < (size_t)FROZEN_CARDS_PER_LAYER ?
                          (int)indicesInLayer.size() : FROZEN_CARDS_PER_LAYER;

        for (int i = 0; i < frozenCount; i++) {
            cards[indicesInLayer[i]].isFrozen = true;
            cards[indicesInLayer[i]].frozenGroupId = -1;  // 临时-1，后续BFS会重新分配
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