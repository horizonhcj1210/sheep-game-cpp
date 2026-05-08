/**
 * @file TempSlot.cpp
 * @brief Temporary slot implementation
 */

#include "../header/TempSlot.h"
#include <QImage>
#include <QDir>

TempSlot::TempSlot() : count_(0), visible_(false) {
    for (int i = 0; i < MAX_TEMP_SLOTS; i++) {
        queue_[i] = -1;
    }
    loadCardIcons();
}

void TempSlot::init() {
    for (int i = 0; i < MAX_TEMP_SLOTS; i++) {
        queue_[i] = -1;
    }
    count_ = 0;
    visible_ = false;
}

void TempSlot::clear() {
    for (int i = 0; i < MAX_TEMP_SLOTS; i++) {
        queue_[i] = -1;
    }
    count_ = 0;
    visible_ = false;
}

void TempSlot::addCard(int id) {
    if (count_ < MAX_TEMP_SLOTS) {
        queue_[count_++] = id;
    }
}

int TempSlot::getCardId(int index) const {
    if (index < 0 || index >= count_) return -1;
    return queue_[index];
}

void TempSlot::removeAt(int index) {
    if (index < 0 || index >= count_) return;
    for (int i = index; i < count_ - 1; i++) {
        queue_[i] = queue_[i + 1];
    }
    count_--;
}

int TempSlot::getTotalHeight() const {
    return count_ * SLOT_H + (count_ > 0 ? (count_ - 1) * SLOT_GAP : 0);
}

void TempSlot::loadCardIcons() {
    QString basePath = "C:\\Users\\Chunjie Hao\\source\\repos\\sheep\\sheep\\card_icons";
    for (int i = 0; i < 16; i++) {
        QString path = basePath + "\\card_" + QString::number(i + 1) + ".png";
        cardImages_[i] = QImage(path);
    }
}

void TempSlot::draw(QPainter& painter) {
    if (!visible_) return;

    painter.setRenderHint(QPainter::Antialiasing);

    int totalH = getTotalHeight();
    int startY = 400 - totalH / 2;

    // Draw wooden fence border
    painter.setPen(QPen(QColor(139, 90, 43), 3));
    int fenceX = SLOT_X - 15;
    int fenceY = startY - 15;
    int fenceW = SLOT_W + 30;
    int fenceH = totalH + 30;
    // Fence posts
    painter.setBrush(QColor(160, 110, 60));
    painter.drawRect(fenceX, fenceY, 8, fenceH);
    painter.drawRect(fenceX + fenceW - 8, fenceY, 8, fenceH);
    // Horizontal rails
    painter.setBrush(QColor(180, 130, 70));
    painter.drawRect(fenceX, fenceY, fenceW, 6);
    painter.drawRect(fenceX, fenceY + fenceH - 6, fenceW, 6);
    // Wood grain
    painter.setPen(QPen(QColor(120, 80, 30), 1));
    for (int post = 0; post < 3; post++) {
        int px = fenceX + 10 + post * (fenceW / 3);
        painter.drawLine(px, fenceY + 8, px, fenceY + fenceH - 8);
    }

    for (int i = 0; i < count_; i++) {
        int x = SLOT_X;
        int y = startY + i * (SLOT_H + SLOT_GAP);

        int id = queue_[i];

        // Draw cream background
        painter.fillRect(x, y, SLOT_W, SLOT_H, QColor(50, 50, 50));
        painter.setPen(QPen(Qt::black, 2));
        painter.drawRect(x, y, SLOT_W, SLOT_H);

        // Draw icon if available, otherwise fallback to number text
        if (id >= 0 && id < 16 && !cardImages_[id].isNull()) {
            int iconSize = SLOT_W - 10;
            QRect iconRect(x + (SLOT_W - iconSize) / 2, y + (SLOT_H - iconSize) / 2, iconSize, iconSize);
            painter.drawImage(iconRect, cardImages_[id]);
        } else {
            QString numStr = QString::number(id + 1);
            QFont font("Arial", 16, QFont::Bold);
            painter.setFont(font);
            painter.setPen(QPen(Qt::white, 1));
            painter.drawText(QRect(x, y, SLOT_W, SLOT_H), Qt::AlignCenter, numStr);
        }
    }
}

int TempSlot::hitTest(int mx, int my) const {
    if (!visible_) return -1;

    int totalH = getTotalHeight();
    int startY = 400 - totalH / 2;

    for (int i = 0; i < count_; i++) {
        int x = SLOT_X;
        int y = startY + i * (SLOT_H + SLOT_GAP);

        if (mx >= x && mx <= x + SLOT_W && my >= y && my <= y + SLOT_H) {
            return i;
        }
    }
    return -1;
}