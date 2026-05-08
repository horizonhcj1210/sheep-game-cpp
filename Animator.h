/**
 * @file Animator.h
 * @brief Animation manager
 */

#pragma once

#include "Common.h"
#include <vector>

struct Particle {
    float x, y;
    float vx, vy;
    COLORREF color;
    float life;
    float psize;
    // Premium fields
    float startLife;
    float rotation;
    float rotationSpeed;
    bool hasTrail;
    float glow;
    int particleType;  // 0=circle, 1=star, 2=sparkle, 3=debris
};

enum AnimType {
    ANIM_TYPE_NONE = 0,
    ANIM_TYPE_ELIMINATE,
    ANIM_TYPE_SHAKE,
    ANIM_TYPE_FLASH,
    ANIM_TYPE_MOVE,
    ANIM_TYPE_SHUFFLE,
    ANIM_TYPE_ICE_SHATTER,
};

struct AnimItem {
    AnimType type;
    int startTime;
    int duration;
    int x, y;
    int param1, param2;
    int cardId;
    bool isUndoMove;
};

class Animator {
public:
    Animator();

    void reset();

    void startEliminate(int x, int y, COLORREF color);
    void startShake(int intensity = 5);
    void startShake(float trauma = 0.3f);
    void updateShake(float deltaTime);
    float getTrauma() const { return trauma_; }
    void startFlash();
    void startMove(int fromX, int fromY, int toX, int toY, int cardId, bool isUndo = false);
    void startIceShatter(int x, int y);

    bool isPlaying() const;
    bool isShaking() const;
    bool isFlashing() const;

    void update(int currentTime);
    void render(QPainter& painter) const;

    int getShakeOffsetX() const;
    int getShakeOffsetY() const;

    int getCompletedMoveCardId();
    bool isUndoMoveCompleted();
    void clearCompletedMove();

    void startShuffleAnim(const std::vector<int>& xs, const std::vector<int>& ys,
                          const std::vector<int>& cardIds);
    void setShuffleTargets(const std::vector<int>& targetXs, const std::vector<int>& targetYs);
    bool isShuffleAnimating() const;

private:
    int currentTime_;
    int lastUpdate;
    bool isShaking_;
    float trauma_;
    float traumaDecay_;
    float shakeIntensity_;
    float shakeOffsetX_;
    float shakeOffsetY_;
    bool isFlashing_;
    int flashStartTime_;
    std::vector<Particle> particles_;
    std::vector<AnimItem> animQueue_;
    int completedMoveCardId_;
    bool hasMoveCompleted_;
    bool undoMoveCompleted_;

    bool isShuffleAnimating_;
    int shuffleStartTime_;
    std::vector<int> shuffleXs_, shuffleYs_;
    std::vector<int> shuffleCardIds_;
    // Vortex shuffle animation
    float shuffleCenterX_, shuffleCenterY_;
    float shuffleAngle_, shuffleProgress_;
    std::vector<int> shuffleTargetXs_, shuffleTargetYs_;
    std::vector<float> shuffleStartAngles_;
    std::vector<float> shuffleRadius_;
};

inline bool Animator::isPlaying() const {
    return isShaking_ || isFlashing_ || !particles_.empty() || !animQueue_.empty();
}
inline bool Animator::isShaking() const { return isShaking_; }
inline bool Animator::isFlashing() const { return isFlashing_; }
inline int Animator::getShakeOffsetX() const { return static_cast<int>(shakeOffsetX_); }
inline int Animator::getShakeOffsetY() const { return static_cast<int>(shakeOffsetY_); }
