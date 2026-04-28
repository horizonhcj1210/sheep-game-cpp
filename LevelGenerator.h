/**
 * @file LevelGenerator.h
 * @brief Level generator
 */

#pragma once

#include "Card.h"
#include <vector>

class LevelGenerator {
public:
    LevelGenerator();

    void generate(std::vector<Card>& outPlayAreaCards,
                  std::vector<int>& outPatternIds);

    int getPatternCount() const { return patternCount_; }

private:
    void selectPatterns();
    void generatePatternSequence(std::vector<int>& patterns, int totalCount);
    void assignPlayAreaPositions(std::vector<Card>& cards);
    void selectFrozenCards(std::vector<Card>& cards);
    void assignFrozenGroupIds(std::vector<Card>& cards);
    void getGridCoords(int layer, int pixelX, int pixelY, int& outGridX, int& outGridY) const;
    int getGridSize(int layer) const;

    int patternCount_;
    int selectedPatterns_[PATTERN_COUNT];

    static constexpr int ADJACENT_OFFSETS[8][2] = {
        {-1, -1}, {0, -1}, {1, -1},
        {-1,  0},          {1,  0},
        {-1,  1}, {0,  1}, {1,  1}
    };
};