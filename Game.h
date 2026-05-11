#pragma once

#include <vector>
#include <QPainter>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QPixmap>
#include "Common.h"
#include "Card.h"
#include "LayerManager.h"
#include "SelectSlot.h"
#include "TempSlot.h"
#include "Animator.h"
#include "LevelGenerator.h"

class Game {
public:
    Game();

    void init();
    void update(int deltaTime);
    void draw(QPainter& painter);
    void onMouseClick(int mx, int my);

    GameState getState() const;
    bool isGameOver() const;
    void drawMenu(QPainter& painter);
    void drawClouds() const;
    bool isInMenu() const { return state_ == GAME_MENU; }
    Rect getStartButtonRect() const { return { 500, 380, 200, 60 }; }
    Rect getSettingsButtonRect() const { return { 20, 20, 38, 38 }; }
    Rect getRestartButtonInPopupRect() const { return { 450, 320, 200, 60 }; }
    Rect getItemButtonRect(ItemType t) const { (void)t; return { 0,0,0,0 }; }
    Rect getRestartButtonRect() const { return { 0,0,0,0 }; }
    Rect getWinBackButtonRect() const { return { 388, 664, 423, 40 }; }
    Rect getLoseBackButtonRect() const { return { 398, 568, 403, 77 }; }
    bool isMouseOverStartButton() const;

private:
    // Menu particle system
    struct MenuParticle {
        float x, y;
        float size;
        float speed;
        float alpha;
        float alphaSpeed;
        int colorType;  // 0=white, 1=light green, 2=light gold
    };
    std::vector<MenuParticle> menuParticles_;
    void initMenuParticles();
    void drawMenuBackground(QPainter& painter);
    void drawMenuParticles(QPainter& painter);
    void drawMenuTitle(QPainter& painter);
    void drawMenuButtons(QPainter& painter);
    void drawMenuGrass(QPainter& painter);

    LayerManager layerMgr_;
    SelectSlot selectSlot_;
    TempSlot tempSlot_;
    Animator animator_;
    LevelGenerator levelGen_;
    std::vector<GrassBlade> grasses_;

    GameState state_;
    int itemCounts_[ITEM_COUNT];
    ItemType activeItem_;
    std::vector<int> patternIds_;
    bool tempSlotUsed_;
    int mouseX_;
    int mouseY_;

    bool tryEliminateMatch();
    void handleLose();
    void handleWin();
    bool hasClickableCards() const;
    bool needShuffle() const;
    void drawItemBar(QPainter& painter);
    void drawWinScreen(QPainter& painter);
    void drawLoseScreen(QPainter& painter);
    void drawSettingsPopup(QPainter& painter);
    void drawBackground(QPainter& painter);
    void drawGrass(QPainter& painter) const;
    void initGrass();

    // Sheep flock animation
    std::vector<Sheep> flock_;
    quint64 lastFlockUpdate_;
    void initFlock();
    void updateFlock(quint64 currentTime);
    void drawSheepFlock(QPainter& painter);
    void drawSingleSheep(QPainter& painter, const Sheep& s, float alpha = 1.0f);

    // Sheep migration animation
    bool sheepMigrationActive_;
    int sheepMigrationTrigger_;  // 1=menu start, 2=game start
    quint64 sheepMigrationStartTime_;
    float sheepMigrationProgress_; // 0.0 to 1.0
    std::vector<Sheep> migrationFlock_;

    void startSheepMigration(int trigger);
    void updateSheepMigration(quint64 currentTime);
    void drawSheepMigration(QPainter& painter);

    // Background music
    QMediaPlayer* bgmPlayer_;
    QAudioOutput* bgmAudioOutput_;
    void initBGM();
    void playBGM();

    // Background image
    QPixmap backgroundImage_;
    QPixmap winBackgroundImage_;
    QPixmap loseBackgroundImage_;
    QPixmap sheepImage_;  // Sheep image for migration animation

    // Settings button
    QPixmap settingsButton_;

    // Unfreeze animation tracking
    Card* unfreezingCard_;

    // Settings
    bool musicEnabled_;
    Rect getMusicButtonRect() const { return { 450, 400, 200, 60 }; }
};

inline GameState Game::getState() const { return state_; }
inline bool Game::isGameOver() const { return state_ != GAME_PLAYING; }