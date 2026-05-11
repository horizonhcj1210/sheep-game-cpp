/**
 * @file Card.h
 * @brief Card data structure
 */

#pragma once

#include "Common.h"
#include <vector>

// ============================================================================
// Card Structure - 卡牌数据结构
// ============================================================================
struct Card {
    int id;                       // 图案ID，0-15共16种图案
    int layer;                   // 图层编号，0-5，0是最底层，被上层遮挡
    int pixelX, pixelY;           // 左上角像素坐标
    int width;                    // 卡牌宽度
    int height;                   // 卡牌高度
    CardShape shape;              // 卡牌形状（预留扩展）
    CoverageType coverage;        // 遮挡类型
    bool eliminated;              // 是否已消除（从游戏移除）
    bool selected;                // 是否已被选中（在卡槽中）
    CardFace face;                // 卡牌朝向（正面/背面）

    // 可点击性相关字段
    bool isExposed;              // 是否可点击（未被完全遮挡时可点击）
    int uniqueId;                // 全局唯一ID（用于动画追踪）

    // 冰冻系统相关字段
    bool isFrozen;               // 是否被冰冻（冰冻卡不能点击）
    int frozenGroupId;           // 冰冻分组ID（相邻同组冰冻卡一起解冻）
    int gridX, gridY;             // 网格坐标（用于BFS算法查找相邻卡牌）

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