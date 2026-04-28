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
    void startFlash();
    void startMove(int fromX, int fromY, int toX, int toY, int cardId, bool isUndo = false);
    void startIceShatter(int x, int y);

    bool isPlaying() const;
    bool isShaking() const;
    bool isFlashing() const;

    void update(int currentTime);
    void render() const;

    int getShakeOffsetX() const;
    int getShakeOffsetY() const;

    int getCompletedMoveCardId();
    bool isUndoMoveCompleted();
    void clearCompletedMove();

    void startShuffleAnim(const std::vector<int>& xs, const std::vector<int>& ys,
                          const std::vector<int>& cardIds);
    bool isShuffleAnimating() const;

private:
    int currentTime_;
    bool isShaking_;
    int shakeStartTime_;
    int shakeIntensity_;
    int shakeOffsetX_;
    int shakeOffsetY_;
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
};

inline bool Animator::isPlaying() const {
    return isShaking_ || isFlashing_ || !particles_.empty() || !animQueue_.empty();
}
inline bool Animator::isShaking() const { return isShaking_; }
inline bool Animator::isFlashing() const { return isFlashing_; }
inline int Animator::getShakeOffsetX() const { return shakeOffsetX_; }
inline int Animator::getShakeOffsetY() const { return shakeOffsetY_; }
