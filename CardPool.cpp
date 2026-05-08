/**
 * @file CardPool.cpp
 * @brief Card pool implementation
 */

#include "../header/CardPool.h"
#include <algorithm>
#include <QImage>
#include <QPixmap>

CardPool::CardPool() : count_(0), isAnimating_(false), animProgress_(0), emptySlotIndex_(-1) {
    for (int i = 0; i < POOL_MAX; i++) {
        slots_[i] = -1;
    }
    loadCardIcons();
}

void CardPool::loadCardIcons() {
    QString basePath = "C:\\Users\\Chunjie Hao\\source\\repos\\sheep\\sheep\\card_icons";
    for (int i = 0; i < 16; i++) {
        QString path = basePath + "\\card_" + QString::number(i + 1) + ".png";
        QPixmap pixmap(path);
        if (!pixmap.isNull()) {
            cardImages_[i] = pixmap.toImage();
        }
    }
}

void CardPool::init() {
    for (int i = 0; i < POOL_MAX; i++) {
        slots_[i] = -1;
    }
    count_ = 0;
    isAnimating_ = false;
    animProgress_ = 0;
    emptySlotIndex_ = -1;
}

void CardPool::addCard(int id) {
    for (int i = 0; i < POOL_MAX; i++) {
        if (slots_[i] == -1) {
            slots_[i] = id;
            count_++;
            break;
        }
    }
}

int CardPool::removeCard(int slotIndex) {
    if (slotIndex < 0 || slotIndex >= POOL_MAX) return -1;
    if (slots_[slotIndex] == -1) return -1;

    int removedId = slots_[slotIndex];
    slots_[slotIndex] = -1;
    count_--;

    compactLeft(slotIndex);

    return removedId;
}

void CardPool::compactLeft(int removedIndex) {
    for (int i = removedIndex; i < POOL_MAX - 1; i++) {
        slots_[i] = slots_[i + 1];
    }
    slots_[POOL_MAX - 1] = -1;
}

void CardPool::startLeftCompact() {
    isAnimating_ = true;
    animProgress_ = 0;
}

void CardPool::updateAnimation(int deltaTime) {
    if (!isAnimating_) return;

    animProgress_ += deltaTime;
    if (animProgress_ >= ANIM_MOVE_DURATION) {
        animProgress_ = ANIM_MOVE_DURATION;
        isAnimating_ = false;
    }
}

void CardPool::draw(QPainter& painter, bool isWarning) const {
    (void)isWarning;

    painter.setRenderHint(QPainter::Antialiasing);

    // Draw wooden fence border around the pool
    painter.setPen(QPen(QColor(139, 90, 43), 3));
    int fenceX = POOL_X - 15;
    int fenceY = POOL_Y - 15;
    int fenceW = POOL_MAX * (CARD_W + SLOT_GAP) + 30;
    int fenceH = CARD_H + 30;
    // Draw fence posts
    painter.setBrush(QColor(160, 110, 60));
    painter.drawRect(fenceX, fenceY, 8, fenceH);
    painter.drawRect(fenceX + fenceW - 8, fenceY, 8, fenceH);
    // Draw horizontal rails
    painter.setBrush(QColor(180, 130, 70));
    painter.drawRect(fenceX, fenceY, fenceW, 6);
    painter.drawRect(fenceX, fenceY + fenceH - 6, fenceW, 6);
    // Wood grain
    painter.setPen(QPen(QColor(120, 80, 30), 1));
    for (int post = 0; post < 5; post++) {
        int px = fenceX + 10 + post * (fenceW / 5);
        painter.drawLine(px, fenceY + 8, px, fenceY + fenceH - 8);
    }

    for (int i = 0; i < POOL_MAX; i++) {
        int x = getSlotX(i);
        int y = getSlotY(i);

        if (slots_[i] != -1) {
            int id = slots_[i];

            // Draw card background - solid cream
            painter.fillRect(x, y, CARD_W, CARD_H, QColor(50, 50, 50));

            // Card border - pure black
            painter.setPen(QPen(Qt::black, 2));
            painter.drawRect(x, y, CARD_W, CARD_H);

            // Draw icon if available
            if (id >= 0 && id < 16 && !cardImages_[id].isNull()) {
                int iconSize = qMin(CARD_W, CARD_H) - 10;
                QRect iconRect(x + (CARD_W - iconSize) / 2, y + (CARD_H - iconSize) / 2, iconSize, iconSize);
                painter.drawImage(iconRect, cardImages_[id]);
            } else {
                // Fallback to number if icon not loaded
                QString numStr = QString::number(id + 1);
                QFont font("Arial", 16, QFont::Bold);
                painter.setFont(font);
                painter.setPen(QPen(Qt::white, 1));
                painter.setBackgroundMode(Qt::TransparentMode);
                painter.drawText(QRect(x, y, CARD_W, CARD_H), Qt::AlignCenter, numStr);
            }
        } else {
            // Empty slot - light wood color
            painter.fillRect(x, y, CARD_W, CARD_H, QColor(200, 170, 130));
            painter.setPen(QPen(QColor(139, 90, 43), 1));
            painter.drawRect(x, y, CARD_W, CARD_H);
        }
    }
}

int CardPool::hitTest(int mx, int my) const {
    for (int i = 0; i < POOL_MAX; i++) {
        if (slots_[i] == -1) continue;

        int x = getSlotX(i);
        int y = getSlotY(i);

        if (mx >= x && mx <= x + CARD_W && my >= y && my <= y + CARD_H) {
            return i;
        }
    }
    return -1;
}