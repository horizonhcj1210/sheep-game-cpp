/**
 * @file SelectSlot.cpp
 * @brief Select slot implementation
 */

#include "../header/SelectSlot.h"
#include <QPainter>
#include <QDir>

SelectSlot::SelectSlot() : count_(0) {
    for (int i = 0; i < SELECT_QUEUE_SIZE; i++) {
        queue_[i] = -1;
    }
    loadCardIcons();
}

void SelectSlot::loadCardIcons() {
    QString basePath = "C:\\Users\\Chunjie Hao\\source\\repos\\sheep\\sheep\\card_icons";
    for (int i = 0; i < 16; i++) {
        QString path = basePath + "\\card_" + QString::number(i + 1) + ".png";
        QPixmap pixmap(path);
        if (!pixmap.isNull()) {
            cardImages_[i] = pixmap.toImage();
        }
    }
}

void SelectSlot::init() {
    for (int i = 0; i < SELECT_QUEUE_SIZE; i++) {
        queue_[i] = -1;
    }
    count_ = 0;
}

void SelectSlot::addCard(int id) {
    if (count_ < SELECT_QUEUE_SIZE) {
        queue_[count_++] = id;
    }
}

void SelectSlot::removeAt(int index) {
    if (index < 0 || index >= count_) return;
    for (int i = index; i < count_ - 1; i++) {
        queue_[i] = queue_[i + 1];
    }
    count_--;
}

void SelectSlot::clear() {
    for (int i = 0; i < SELECT_QUEUE_SIZE; i++) {
        queue_[i] = -1;
    }
    count_ = 0;
}

void SelectSlot::draw(QPainter& painter) {
    painter.setRenderHint(QPainter::Antialiasing);

    // Outer glow layers
    for (int g = 4; g >= 1; g--) {
        int offset = g * 3;
        painter.setPen(QPen(QColor(80, 120, 160, 20), 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QUEUE_X - 5 - offset, QUEUE_Y - 5 - offset,
                               QUEUE_SLOTS * CARD_W + 10 + offset * 2,
                               CARD_H + 10 + offset * 2, 8, 8);
    }

    // Glass panel gradient background
    QLinearGradient glassGrad(QUEUE_X - 5, QUEUE_Y - 5,
                              QUEUE_X - 5, QUEUE_Y - 5 + CARD_H + 10);
    glassGrad.setColorAt(0, QColor(200, 225, 245, 50));
    glassGrad.setColorAt(0.3, QColor(180, 210, 235, 40));
    glassGrad.setColorAt(0.7, QColor(180, 210, 235, 40));
    glassGrad.setColorAt(1, QColor(160, 200, 230, 55));

    painter.fillRect(QUEUE_X - 5, QUEUE_Y - 5,
                     QUEUE_SLOTS * CARD_W + 10, CARD_H + 10, glassGrad);

    // Premium border with shimmer
    quint64 t = getCurrentTick();
    float shimmerPos = fmodf(t * 0.0003f, 1.0f);

    painter.setPen(QPen(QColor(100, 140, 180, 200), 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QUEUE_X - 5, QUEUE_Y - 5,
                           QUEUE_SLOTS * CARD_W + 10, CARD_H + 10, 6, 6);

    // Shimmer line moving across
    int shimmerX = QUEUE_X - 5 + static_cast<int>(shimmerPos * (QUEUE_SLOTS * CARD_W + 20));
    painter.setPen(QPen(QColor(255, 255, 255, 60), 2));
    painter.drawLine(shimmerX, QUEUE_Y - 3, shimmerX, QUEUE_Y + CARD_H + 3);

    // Draw wooden fence border around the entire slot area
    painter.setPen(QPen(QColor(139, 90, 43), 3)); // Brown wood color
    int fenceX = QUEUE_X - 15;
    int fenceY = QUEUE_Y - 15;
    int fenceW = QUEUE_SLOTS * CARD_W + 30;
    int fenceH = CARD_H + 30;
    // Draw fence posts (vertical bars)
    painter.setBrush(QColor(160, 110, 60));
    painter.drawRect(fenceX, fenceY, 8, fenceH); // Left post
    painter.drawRect(fenceX + fenceW - 8, fenceY, 8, fenceH); // Right post
    // Draw horizontal rails
    painter.setBrush(QColor(180, 130, 70));
    painter.drawRect(fenceX, fenceY, fenceW, 6); // Top rail
    painter.drawRect(fenceX, fenceY + fenceH - 6, fenceW, 6); // Bottom rail
    // Add wood grain details
    painter.setPen(QPen(QColor(120, 80, 30), 1));
    for (int post = 0; post < 3; post++) {
        int px = fenceX + 10 + post * (fenceW / 3);
        painter.drawLine(px, fenceY + 8, px, fenceY + fenceH - 8);
    }

    // Draw each slot
    for (int i = 0; i < QUEUE_SLOTS; i++) {
        int x = QUEUE_X + i * CARD_W;
        int y = QUEUE_Y;

        if (i < count_ && queue_[i] >= 0) {
            int id = queue_[i];

            // Card background - solid cream
            painter.fillRect(x, y, CARD_W, CARD_H, QColor(50, 50, 50));

            // Card border - pure black
            painter.setPen(QPen(Qt::black, 2));
            painter.drawRect(x, y, CARD_W, CARD_H);

            // Draw icon if available
            if (id >= 0 && id < 16 && !cardImages_[id].isNull()) {
                int iconSize = CARD_W - 10;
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

int SelectSlot::hitTest(int mx, int my) const {
    for (int i = 0; i < QUEUE_SLOTS; i++) {
        int x = QUEUE_X + i * CARD_W;
        int y = QUEUE_Y;
        if (mx >= x && mx <= x + CARD_W && my >= y && my <= y + CARD_H) {
            return i;
        }
    }
    return -1;
}
