#pragma once

#include <vector>
#include "Common.h"
#include "Card.h"
#include "LayerManager.h"
#include "SelectSlot.h"
#include "TempSlot.h"
#include "Animator.h"
#include "LevelGenerator.h"

class Game
{
public:
    Game();

    void init();
    void update(int deltaTime);
    void draw();
    void onMouseClick(int mx, int my);

    GameState getState() const;
    bool isGameOver() const;
    Rect getItemButtonRect(ItemType itemType) const;
    Rect getRestartButtonRect() const;

private:
    LayerManager layerMgr_;
    SelectSlot selectSlot_;
    TempSlot tempSlot_;
    Animator animator_;
    LevelGenerator levelGen_;

    GameState state_;
    int itemCounts_[ITEM_COUNT];
    ItemType activeItem_;
    std::vector<int> patternIds_;
    bool tempSlotUsed_;

    bool tryEliminateMatch();
    void handleLose();
    void handleWin();
    bool hasClickableCards() const;
    bool needShuffle() const;
    void drawItemBar();
    void drawWinScreen();
    void drawLoseScreen();
};

inline GameState Game::getState() const { return state_; }
inline bool Game::isGameOver() const { return state_ != GAME_PLAYING; }