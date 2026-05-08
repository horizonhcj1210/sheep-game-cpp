/**
 * @file Animator.cpp
 * @brief Animation manager implementation
 */

#include "../header/Animator.h"
#include <cstdlib>
#include <cmath>

Animator::Animator()
    : currentTime_(0), lastUpdate(0), isShaking_(false), trauma_(0.0f), traumaDecay_(TRAUMA_DECAY),
    shakeIntensity_(SHAKE_INTENSITY), shakeOffsetX_(0), shakeOffsetY_(0),
    isFlashing_(false), flashStartTime_(0),
    completedMoveCardId_(-1), hasMoveCompleted_(false), undoMoveCompleted_(false),
    isShuffleAnimating_(false), shuffleStartTime_(0),
    shuffleCenterX_(0), shuffleCenterY_(0), shuffleAngle_(0), shuffleProgress_(0) {
}

void Animator::reset() {
    currentTime_ = 0;
    lastUpdate = 0;
    isShaking_ = false;
    trauma_ = 0.0f;
    shakeOffsetX_ = 0;
    shakeOffsetY_ = 0;
    isFlashing_ = false;
    particles_.clear();
    animQueue_.clear();
    isShuffleAnimating_ = false;
    shuffleXs_.clear();
    shuffleYs_.clear();
    shuffleCardIds_.clear();
}

void Animator::startEliminate(int x, int y, COLORREF color) {
    // Phase 1: 20 main burst particles (circle type, with trails, moderate glow)
    for (int i = 0; i < 20; i++) {
        Particle p;
        p.x = static_cast<float>(x + CARD_WIDTH / 2);
        p.y = static_cast<float>(y + CARD_HEIGHT / 2);

        float angle = static_cast<float>(rand() % 360) * 3.14159f / 180.0f;
        float speed = static_cast<float>((rand() % 200 + 50) / 100.0f);
        p.vx = cosf(angle) * speed;
        p.vy = sinf(angle) * speed;

        p.color = color;
        p.life = 0.5f;
        p.psize = static_cast<float>(rand() % 5 + 2) / 10.0f;
        p.startLife = 0.5f;
        p.rotation = 0.0f;
        p.rotationSpeed = 0.0f;
        p.hasTrail = true;
        p.glow = 0.4f;
        p.particleType = 0;  // circle

        particles_.push_back(p);
    }

    // Phase 2: 10 white sparkle particles (sparkle type, high glow, trails)
    for (int i = 0; i < 10; i++) {
        Particle p;
        p.x = static_cast<float>(x + CARD_WIDTH / 2);
        p.y = static_cast<float>(y + CARD_HEIGHT / 2);

        float angle = static_cast<float>(rand() % 360) * 3.14159f / 180.0f;
        float speed = static_cast<float>((rand() % 150 + 30) / 100.0f);
        p.vx = cosf(angle) * speed;
        p.vy = sinf(angle) * speed - 0.5f;

        p.color = WHITE;
        p.life = 0.5f;
        p.psize = static_cast<float>(rand() % 3 + 1) / 10.0f;
        p.startLife = 0.5f;
        p.rotation = 0.0f;
        p.rotationSpeed = 0.0f;
        p.hasTrail = true;
        p.glow = 0.8f;
        p.particleType = 2;  // sparkle

        particles_.push_back(p);
    }
}

void Animator::startShake(int intensity) {
    if (isShaking_) return;  // Prevent restarting shake
    isShaking_ = true;
    shakeIntensity_ = static_cast<float>(intensity);
    shakeOffsetX_ = 0;
    shakeOffsetY_ = 0;
}

void Animator::startShake(float trauma) {
    trauma_ = qMin(trauma_ + trauma, 1.0f);
    isShaking_ = true;
}

void Animator::updateShake(float deltaTime) {
    if (trauma_ > 0.0f) {
        trauma_ = qMax(0.0f, trauma_ - traumaDecay_ * deltaTime / 1000.0f);
        float shake = trauma_ * trauma_;
        shakeOffsetX_ = (rand() % 100 < 50 ? 1 : -1) * static_cast<int>(shake * shakeIntensity_ * 2);
        shakeOffsetY_ = (rand() % 100 < 50 ? 1 : -1) * static_cast<int>(shake * shakeIntensity_ * 2);
        isShaking_ = true;
    } else {
        shakeOffsetX_ = 0;
        shakeOffsetY_ = 0;
        isShaking_ = false;
    }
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
    int deltaTime = currentTime - lastUpdate;
    lastUpdate = currentTime;
    currentTime_ = currentTime;

    if (trauma_ > 0.0f) {
        trauma_ = qMax(0.0f, trauma_ - traumaDecay_ * static_cast<float>(deltaTime) / 1000.0f);
        float shake = trauma_ * trauma_;
        shakeOffsetX_ = (rand() % 100 < 50 ? 1 : -1) * static_cast<int>(shake * shakeIntensity_ * 2);
        shakeOffsetY_ = (rand() % 100 < 50 ? 1 : -1) * static_cast<int>(shake * shakeIntensity_ * 2);
        isShaking_ = true;
    } else {
        shakeOffsetX_ = 0;
        shakeOffsetY_ = 0;
        isShaking_ = false;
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
        it->vy += PARTICLE_GRAVITY;
        it->life -= PARTICLE_FADE_RATE * 0.02f;
        it->vx *= PARTICLE_AIR_RESISTANCE;
        it->vy *= PARTICLE_AIR_RESISTANCE;
        it->rotation += it->rotationSpeed;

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

void Animator::render(QPainter& painter) const {
    EasyXWrapper ex(&painter);

    for (const auto& p : particles_) {
        int alpha = static_cast<int>(p.life * 255);
        COLORREF color = p.color;

        int r = GetRValue(color);
        int g = GetGValue(color);
        int b = GetBValue(color);

        // Apply glow effect with semi-transparent larger circles behind
        if (p.glow > 0.0f) {
            int glowAlpha = static_cast<int>(p.life * p.glow * 100);
            ex.setfillcolor(RGB(r, g, b));
            painter.setOpacity(static_cast<double>(glowAlpha) / 255.0);
            ex.circle(static_cast<int>(p.x), static_cast<int>(p.y), static_cast<int>(p.psize * 20));
            painter.setOpacity(1.0);
        }

        // Draw particle trails if hasTrail is true
        if (p.hasTrail && p.startLife > 0.0f) {
            float trailLife = p.life / p.startLife;
            int trailAlpha = static_cast<int>(trailLife * 150);
            painter.setOpacity(static_cast<double>(trailAlpha) / 255.0);
            ex.setfillcolor(RGB(r, g, b));

            // Draw trail as smaller circles behind the particle
            for (int t = 1; t <= 3; t++) {
                float trailX = p.x - p.vx * t * 0.5f;
                float trailY = p.y - p.vy * t * 0.5f;
                int trailSize = static_cast<int>(p.psize * 10 * (1.0f - t * 0.25f));
                if (trailSize > 0) {
                    ex.circle(static_cast<int>(trailX), static_cast<int>(trailY), trailSize);
                }
            }
            painter.setOpacity(1.0);
        }

        // Draw rotation for debris type
        if (p.particleType == 3) {  // debris
            painter.save();
            painter.translate(p.x, p.y);
            painter.rotate(p.rotation * 180.0f / 3.14159f);
            ex.setfillcolor(RGB(r, g, b));
            int size = static_cast<int>(p.psize * 10);
            ex.solidrectangle(-size, -size / 2, size, size / 2);
            painter.restore();
        } else if (p.particleType == 2) {  // sparkle
            // Draw star shape for sparkle
            painter.save();
            painter.translate(p.x, p.y);
            float starRotation = p.rotation * 180.0f / 3.14159f;
            painter.rotate(starRotation);
            ex.setfillcolor(RGB(r, g, b));
            int size = static_cast<int>(p.psize * 10);
            // Draw 4-point star
            QPoint starPoints[8] = {
                QPoint(0, -size * 2),
                QPoint(size / 3, -size / 3),
                QPoint(size * 2, 0),
                QPoint(size / 3, size / 3),
                QPoint(0, size * 2),
                QPoint(-size / 3, size / 3),
                QPoint(-size * 2, 0),
                QPoint(-size / 3, -size / 3),
            };
            ex.polygon(starPoints, 8);
            painter.restore();
        } else {
            // Default: circle for regular particles
            ex.setfillcolor(RGB(r, g, b));
            ex.circle(
                static_cast<int>(p.x),
                static_cast<int>(p.y),
                static_cast<int>(p.psize * 10)
            );
        }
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

        ex.setfillcolor(color);
        ex.solidrectangle(
            static_cast<int>(x), static_cast<int>(y),
            static_cast<int>(x + CARD_WIDTH), static_cast<int>(y + CARD_HEIGHT)
        );
        ex.setlinecolor(RGB(50, 50, 50));
        ex.setlinestyle(PS_SOLID, 1);
        ex.rectangle(
            static_cast<int>(x), static_cast<int>(y),
            static_cast<int>(x + CARD_WIDTH), static_cast<int>(y + CARD_HEIGHT)
        );
    }

    // Draw shuffle animation - vortex spiral effect
    if (isShuffleAnimating_) {
        int elapsed = currentTime_ - shuffleStartTime_;
        float t = static_cast<float>(elapsed) / ANIM_SHUFFLE_DURATION;
        float currentAngle = fmodf(elapsed * 0.002f, 6.28318f);  // Rotation based on elapsed time

        // Card colors
        static const COLORREF SHUFFLE_COLORS[PATTERN_COUNT] = {
            RGB(220, 50, 50), RGB(220, 120, 50), RGB(220, 180, 50), RGB(50, 180, 50),
            RGB(50, 180, 150), RGB(50, 120, 220), RGB(150, 50, 220), RGB(220, 50, 150),
            RGB(180, 120, 80), RGB(100, 100, 100), RGB(80, 160, 80), RGB(220, 80, 80),
            RGB(80, 80, 200), RGB(200, 100, 150), RGB(100, 200, 200), RGB(150, 150, 80),
        };

        // Draw vortex center glow
        float vortexRadius = 30.0f + t * 50.0f;
        QColor vortexColor = QColor(100, 150, 255, static_cast<int>(150 * (1.0f - t)));
        QRadialGradient gradient(shuffleCenterX_, shuffleCenterY_, vortexRadius);
        gradient.setColorAt(0, QColor(200, 220, 255, 200));
        gradient.setColorAt(0.5, QColor(100, 150, 255, 100));
        gradient.setColorAt(1, QColor(50, 100, 200, 0));
        ex.setfillcolor(RGB(150, 180, 255));
        // Draw vortex spiral lines using small rectangles
        for (int i = 0; i < 8; i++) {
            float angle = currentAngle + i * 3.14159f / 4.0f;
            int spiralX = static_cast<int>(shuffleCenterX_ + cosf(angle) * vortexRadius * t);
            int spiralY = static_cast<int>(shuffleCenterY_ + sinf(angle) * vortexRadius * t);
            ex.setfillcolor(RGB(150, 180, 255));
            ex.fillellipse(spiralX, spiralY, 3, 3);
        }

        // Calculate positions based on phase
        for (size_t i = 0; i < shuffleXs_.size() && i < shuffleCardIds_.size(); i++) {
            float x, y;

            // Phase 1 (0-40%): Cards spiral inward
            if (t < VORTEX_INWARD_DURATION) {
                float phaseT = t / VORTEX_INWARD_DURATION;
                float angle = shuffleStartAngles_[i] + phaseT * 4.0f * 3.14159f;  // 2 rotations
                float radius = shuffleRadius_[i] * (1.0f - phaseT);
                x = shuffleCenterX_ + cosf(angle) * radius;
                y = shuffleCenterY_ + sinf(angle) * radius;
            }
            // Phase 2 (40-75%): Cards spin in tight vortex
            else if (t < VORTEX_INWARD_DURATION + VORTEX_SPIN_DURATION) {
                float phaseT = (t - VORTEX_INWARD_DURATION) / VORTEX_SPIN_DURATION;
                float angle = shuffleStartAngles_[i] + 4.0f * 3.14159f + phaseT * 6.0f * 3.14159f;  // 3 more rotations
                float radius = 20.0f + phaseT * 30.0f;
                x = shuffleCenterX_ + cosf(angle) * radius;
                y = shuffleCenterY_ + sinf(angle) * radius;
            }
            // Phase 3 (75-100%): Cards fly out to new positions
            else {
                float phaseT = (t - VORTEX_INWARD_DURATION - VORTEX_SPIN_DURATION) / VORTEX_OUTWARD_DURATION;
                float angle = shuffleStartAngles_[i] + 10.0f * 3.14159f + phaseT * 2.0f * 3.14159f;
                float radius = 50.0f * (1.0f - phaseT);
                x = shuffleCenterX_ + cosf(angle) * radius + (shuffleTargetXs_[i] - shuffleCenterX_) * phaseT;
                y = shuffleCenterY_ + sinf(angle) * radius + (shuffleTargetYs_[i] - shuffleCenterY_) * phaseT;

                // Add spin during outward flight
                float spinOffset = sinf(phaseT * 3.14159f * 4.0f) * 5.0f;
                x += cosf(angle + 3.14159f / 2.0f) * spinOffset;
                y += sinf(angle + 3.14159f / 2.0f) * spinOffset;
            }

            COLORREF color = SHUFFLE_COLORS[shuffleCardIds_[i] % PATTERN_COUNT];

            // Draw card with shadow
            ex.setfillcolor(RGB(20, 20, 30));
            ex.solidrectangle(static_cast<int>(x) + 3, static_cast<int>(y) + 3,
                           static_cast<int>(x + CARD_WIDTH), static_cast<int>(y + CARD_HEIGHT));
            ex.setfillcolor(color);
            ex.solidrectangle(static_cast<int>(x), static_cast<int>(y),
                           static_cast<int>(x + CARD_WIDTH), static_cast<int>(y + CARD_HEIGHT));
            ex.setlinecolor(RGB(50, 50, 50));
            ex.setlinestyle(PS_SOLID, 1);
            ex.rectangle(static_cast<int>(x), static_cast<int>(y),
                       static_cast<int>(x + CARD_WIDTH), static_cast<int>(y + CARD_HEIGHT));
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

    // Calculate center of all cards
    float sumX = 0, sumY = 0;
    for (int x : xs) sumX += x;
    for (int y : ys) sumY += y;
    shuffleCenterX_ = sumX / static_cast<float>(xs.size());
    shuffleCenterY_ = sumY / static_cast<float>(ys.size());

    // Initialize vortex animation data
    shuffleTargetXs_ = xs;  // Will be set from LayerManager after shuffle
    shuffleTargetYs_ = ys;
    shuffleStartAngles_.clear();
    shuffleRadius_.clear();

    // Calculate starting angle and radius for each card based on distance from center
    for (size_t i = 0; i < xs.size(); i++) {
        float dx = xs[i] - shuffleCenterX_;
        float dy = ys[i] - shuffleCenterY_;
        float angle = atan2f(dy, dx);
        float radius = sqrtf(dx * dx + dy * dy);
        shuffleStartAngles_.push_back(angle);
        shuffleRadius_.push_back(radius);
    }

    shuffleAngle_ = 0.0f;
    shuffleProgress_ = 0.0f;
}

bool Animator::isShuffleAnimating() const {
    return isShuffleAnimating_;
}

void Animator::setShuffleTargets(const std::vector<int>& targetXs, const std::vector<int>& targetYs) {
    shuffleTargetXs_ = targetXs;
    shuffleTargetYs_ = targetYs;
}

void Animator::startIceShatter(int x, int y) {
    for (int i = 0; i < 15; i++) {
        Particle p;
        p.x = static_cast<float>(x + CARD_WIDTH / 2);
        p.y = static_cast<float>(y + CARD_HEIGHT / 2);

        float angle = static_cast<float>(rand() % 360) * 3.14159f / 180.0f;
        float speed = static_cast<float>((rand() % 150 + 80) / 100.0f);
        p.vx = cosf(angle) * speed;
        p.vy = sinf(angle) * speed - 1.0f;

        p.color = (i % 2 == 0) ? ICE_COLOR : ICE_EDGE_COLOR;
        p.life = 0.4f;
        p.psize = static_cast<float>(rand() % 8 + 3) / 10.0f;
        p.startLife = 0.4f;
        p.rotation = 0.0f;
        p.rotationSpeed = 0.0f;
        p.hasTrail = false;
        p.glow = 0.2f;
        p.particleType = 0;  // circle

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