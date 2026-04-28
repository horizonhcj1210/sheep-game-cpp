/**
 * @file Animator.cpp
 * @brief Animation manager implementation
 */

#include "../header/Animator.h"
#include <cstdlib>
#include <cmath>

Animator::Animator()
    : currentTime_(0), isShaking_(false), shakeStartTime_(0), shakeIntensity_(0),
    shakeOffsetX_(0), shakeOffsetY_(0), isFlashing_(false), flashStartTime_(0),
    completedMoveCardId_(-1), hasMoveCompleted_(false), undoMoveCompleted_(false),
    isShuffleAnimating_(false), shuffleStartTime_(0) {
}

void Animator::reset() {
    currentTime_ = 0;
    isShaking_ = false;
    isFlashing_ = false;
    shakeOffsetX_ = 0;
    shakeOffsetY_ = 0;
    particles_.clear();
    animQueue_.clear();
    isShuffleAnimating_ = false;
    shuffleXs_.clear();
    shuffleYs_.clear();
    shuffleCardIds_.clear();
}

void Animator::startEliminate(int x, int y, COLORREF color) {
    for (int i = 0; i < 50; i++) {
        Particle p;
        p.x = static_cast<float>(x + CARD_WIDTH / 2);
        p.y = static_cast<float>(y + CARD_HEIGHT / 2);

        float angle = static_cast<float>(rand() % 360) * 3.14159f / 180.0f;
        float speed = static_cast<float>((rand() % 200 + 50) / 100.0f);
        p.vx = cosf(angle) * speed;
        p.vy = sinf(angle) * speed;

        p.color = color;
        p.life = 1.0f;
        p.psize = static_cast<float>(rand() % 5 + 2) / 10.0f;

        particles_.push_back(p);
    }
}

void Animator::startShake(int intensity) {
    if (isShaking_) return;  // Prevent restarting shake
    isShaking_ = true;
    shakeStartTime_ = currentTime_;
    shakeIntensity_ = intensity;
    shakeOffsetX_ = 0;
    shakeOffsetY_ = 0;
}

void Animator::startFlash() {
    if (isFlashing_) return;  // Prevent restarting flash
    isFlashing_ = true;
    flashStartTime_ = currentTime_;
}

void Animator::startMove(int fromX, int fromY, int toX, int toY, int cardId, bool isUndo) {
    AnimItem item;
    item.type = ANIM_TYPE_MOVE;
    item.startTime = currentTime_;
    item.duration = ANIM_MOVE_DURATION;
    item.x = fromX;
    item.y = fromY;
    item.param1 = toX;
    item.param2 = toY;
    item.cardId = cardId;
    item.isUndoMove = isUndo;
    animQueue_.push_back(item);
}

void Animator::update(int currentTime) {
    currentTime_ = currentTime;

    if (isShaking_) {
        int elapsed = currentTime_ - shakeStartTime_;
        if (elapsed <= ANIM_SHAKE_DURATION) {
            shakeOffsetX_ = (rand() % 2 == 0 ? 1 : -1) * (rand() % shakeIntensity_);
            shakeOffsetY_ = (rand() % 2 == 0 ? 1 : -1) * (rand() % shakeIntensity_);
        } else {
            isShaking_ = false;
            shakeOffsetX_ = 0;
            shakeOffsetY_ = 0;
        }
    }

    if (isFlashing_) {
        int elapsed = currentTime_ - flashStartTime_;
        if (elapsed > 100) {
            isFlashing_ = false;
        }
    }

    for (auto it = particles_.begin(); it != particles_.end(); ) {
        it->x += it->vx;
        it->y += it->vy;
        it->vy += 0.1f;
        it->life -= 0.02f;
        it->vx *= 0.98f;
        it->vy *= 0.98f;

        if (it->life <= 0) {
            it = particles_.erase(it);
        } else {
            ++it;
        }
    }

    for (auto it = animQueue_.begin(); it != animQueue_.end(); ) {
        int elapsed = currentTime_ - it->startTime;
        if (elapsed >= it->duration) {
            if (it->type == ANIM_TYPE_MOVE) {
                completedMoveCardId_ = it->cardId;
                hasMoveCompleted_ = true;
                if (it->isUndoMove) {
                    undoMoveCompleted_ = true;
                }
            }
            it = animQueue_.erase(it);
        } else {
            ++it;
        }
    }

    // Update shuffle animation
    if (isShuffleAnimating_) {
        int elapsed = currentTime_ - shuffleStartTime_;
        if (elapsed >= ANIM_SHUFFLE_DURATION) {
            isShuffleAnimating_ = false;
        }
    }
}

void Animator::render() const {
    for (const auto& p : particles_) {
        int alpha = static_cast<int>(p.life * 255);
        COLORREF color = p.color;

        int r = GetRValue(color);
        int g = GetGValue(color);
        int b = GetBValue(color);

        setfillcolor(RGB(r, g, b));
        solidrectangle(
            static_cast<int>(p.x - p.psize * 10),
            static_cast<int>(p.y - p.psize * 10),
            static_cast<int>(p.x + p.psize * 10),
            static_cast<int>(p.y + p.psize * 10)
        );
    }

    for (const auto& anim : animQueue_) {
        int elapsed = currentTime_ - anim.startTime;
        float t = static_cast<float>(elapsed) / anim.duration;
        if (t < 0 || t > 1) continue;

        float x = lerp(static_cast<float>(anim.x), static_cast<float>(anim.param1), t);
        float y = lerp(static_cast<float>(anim.y), static_cast<float>(anim.param2), t);

        // Draw actual card with pattern color
        static const COLORREF COLORS[PATTERN_COUNT] = {
            RGB(220, 50, 50), RGB(220, 120, 50), RGB(220, 180, 50), RGB(50, 180, 50),
            RGB(50, 180, 150), RGB(50, 120, 220), RGB(150, 50, 220), RGB(220, 50, 150),
            RGB(180, 120, 80), RGB(100, 100, 100), RGB(80, 160, 80), RGB(220, 80, 80),
            RGB(80, 80, 200), RGB(200, 100, 150), RGB(100, 200, 200), RGB(150, 150, 80),
        };
        COLORREF color = COLORS[anim.cardId % PATTERN_COUNT];

        setfillcolor(color);
        solidrectangle(
            static_cast<int>(x), static_cast<int>(y),
            static_cast<int>(x + CARD_WIDTH), static_cast<int>(y + CARD_HEIGHT)
        );
        setlinecolor(RGB(50, 50, 50));
        setlinestyle(PS_SOLID, 1);
        rectangle(
            static_cast<int>(x), static_cast<int>(y),
            static_cast<int>(x + CARD_WIDTH), static_cast<int>(y + CARD_HEIGHT)
        );
    }

    // Draw shuffle animation - cards flash/glitch effect
    if (isShuffleAnimating_) {
        int elapsed = currentTime_ - shuffleStartTime_;
        float t = static_cast<float>(elapsed) / ANIM_SHUFFLE_DURATION;

        static const COLORREF COLORS[PATTERN_COUNT] = {
            RGB(220, 50, 50), RGB(220, 120, 50), RGB(220, 180, 50), RGB(50, 180, 50),
            RGB(50, 180, 150), RGB(50, 120, 220), RGB(150, 50, 220), RGB(220, 50, 150),
            RGB(180, 120, 80), RGB(100, 100, 100), RGB(80, 160, 80), RGB(220, 80, 80),
            RGB(80, 80, 200), RGB(200, 100, 150), RGB(100, 200, 200), RGB(150, 150, 80),
        };

        // Flash effect: cards rapidly appear/disappear with random offsets
        for (size_t i = 0; i < shuffleXs_.size() && i < shuffleCardIds_.size(); i++) {
            int offsetX = (rand() % 10 - 5);
            int offsetY = (rand() % 10 - 5);

            float x = static_cast<float>(shuffleXs_[i] + offsetX);
            float y = static_cast<float>(shuffleYs_[i] + offsetY);

            COLORREF color = COLORS[shuffleCardIds_[i] % PATTERN_COUNT];

            // Random alpha-like effect by flickering
            if ((elapsed / 50) % 2 == 0) {
                setfillcolor(color);
                solidrectangle(static_cast<int>(x), static_cast<int>(y),
                               static_cast<int>(x + CARD_WIDTH), static_cast<int>(y + CARD_HEIGHT));
                setlinecolor(RGB(50, 50, 50));
                setlinestyle(PS_SOLID, 1);
                rectangle(static_cast<int>(x), static_cast<int>(y),
                          static_cast<int>(x + CARD_WIDTH), static_cast<int>(y + CARD_HEIGHT));
            }
        }
    }
}

void Animator::startShuffleAnim(const std::vector<int>& xs, const std::vector<int>& ys,
                                  const std::vector<int>& cardIds) {
    shuffleXs_ = xs;
    shuffleYs_ = ys;
    shuffleCardIds_ = cardIds;
    shuffleStartTime_ = currentTime_;
    isShuffleAnimating_ = true;
}

bool Animator::isShuffleAnimating() const {
    return isShuffleAnimating_;
}

void Animator::startIceShatter(int x, int y) {
    for (int i = 0; i < ICE_PARTICLE_COUNT; i++) {
        Particle p;
        p.x = static_cast<float>(x + CARD_WIDTH / 2);
        p.y = static_cast<float>(y + CARD_HEIGHT / 2);

        float angle = static_cast<float>(rand() % 360) * 3.14159f / 180.0f;
        float speed = static_cast<float>((rand() % 150 + 80) / 100.0f);
        p.vx = cosf(angle) * speed;
        p.vy = sinf(angle) * speed - 1.0f;

        p.color = (i % 2 == 0) ? ICE_COLOR : ICE_EDGE_COLOR;
        p.life = 1.0f;
        p.psize = static_cast<float>(rand() % 8 + 3) / 10.0f;

        particles_.push_back(p);
    }
}

bool Animator::isUndoMoveCompleted() {
    return undoMoveCompleted_;
}

int Animator::getCompletedMoveCardId() {
    if (hasMoveCompleted_) {
        return completedMoveCardId_;
    }
    return -1;
}

void Animator::clearCompletedMove() {
    hasMoveCompleted_ = false;
    undoMoveCompleted_ = false;
    completedMoveCardId_ = -1;
}