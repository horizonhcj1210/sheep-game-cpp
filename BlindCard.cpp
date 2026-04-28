/**
 * @file BlindCard.cpp
 * @brief Blind card area implementation
 */

#include "../header/BlindCard.h"
#include <algorithm>

BlindCardArea::BlindCardArea() {
}

void BlindCardArea::init(const int* cardIds, int count) {
    cards_.clear();

    for (int i = 0; i < BLIND_CARD_COUNT; i++) {
        Card card;
        card.id = cardIds[i % count];
        card.layer = -1;
        card.pixelX = 0;
        card.pixelY = 0;
        card.face = FACE_BACK;
        card.eliminated = false;
        card.selected = false;

        cards_.push_back(card);
    }

    for (int i = 0; i < static_cast<int>(cards_.size()); i++) {
        int row = i / CARDS_PER_ROW;
        int col = i % CARDS_PER_ROW;
        cards_[i].pixelX = AREA_X + col * (CARD_W + CARD_GAP);
        cards_[i].pixelY = AREA_Y + row * (CARD_H + CARD_GAP);
    }
}

Card* BlindCardArea::getTopCard() {
    if (isEmpty()) return nullptr;
    return &cards_.back();
}

const Card* BlindCardArea::getTopCard() const {
    if (isEmpty()) return nullptr;
    return &cards_.back();
}

Card* BlindCardArea::flipTopCard() {
    if (isEmpty()) return nullptr;

    Card* card = &cards_.back();
    card->face = FACE_FRONT;
    return card;
}

void BlindCardArea::draw() const {
    for (int i = 0; i < static_cast<int>(cards_.size()); i++) {
        const Card& card = cards_[i];
        if (card.eliminated) continue;

        if (card.face == FACE_BACK) {
            setfillcolor(RGB(180, 180, 180));
            solidrectangle(card.pixelX, card.pixelY,
                          card.pixelX + CARD_W, card.pixelY + CARD_H);

            setlinecolor(RGB(150, 150, 150));
            setlinestyle(PS_SOLID, 1);
            for (int j = 0; j < 5; j++) {
                int offset = j * 20;
                line(card.pixelX + offset, card.pixelY,
                     card.pixelX, card.pixelY + offset);
            }
        } else {
            COLORREF color = card.getPatternColor();
            setfillcolor(color);
            solidrectangle(card.pixelX, card.pixelY,
                          card.pixelX + CARD_W, card.pixelY + CARD_H);

            settextstyle(20, 0, L"Arial");
            setbkcolor(color);
            setcolor(WHITE);
            wchar_t txt[4];
            swprintf_s(txt, L"%d", card.id + 1);
            outtextxy(card.pixelX + CARD_W / 2 - 10, card.pixelY + CARD_H / 2 - 10, txt);
        }

        setlinecolor(RGB(100, 100, 100));
        setlinestyle(PS_SOLID, 1);
        rectangle(card.pixelX, card.pixelY,
                  card.pixelX + CARD_W, card.pixelY + CARD_H);
    }
}

bool BlindCardArea::hitTestTopCard(int mx, int my) const {
    if (isEmpty()) return false;

    const Card* top = getTopCard();
    return mx >= top->pixelX && mx <= top->pixelX + CARD_W &&
           my >= top->pixelY && my <= top->pixelY + CARD_H;
}