#include "../header/Game.h"
#include <algorithm>
#include <cstdlib>

Game::Game()
    : state_(GAME_PLAYING), activeItem_(ITEM_COUNT), tempSlotUsed_(false) {
    for (int i = 0; i < ITEM_COUNT; i++) {
        itemCounts_[i] = 0;
    }
}

void Game::init() {
    layerMgr_.init();
    selectSlot_.init();
    tempSlot_.init();
    animator_.reset();

    std::vector<Card> playAreaCards;
    levelGen_.generate(playAreaCards, patternIds_);

    for (auto& card : playAreaCards) {
        layerMgr_.addCard(card.layer, card);
    }

    itemCounts_[ITEM_UNDO] = ITEM_UNDO_COUNT;
    itemCounts_[ITEM_SHUFFLE] = ITEM_SHUFFLE_COUNT;
    itemCounts_[ITEM_CLEAR] = ITEM_CLEAR_COUNT;
    activeItem_ = ITEM_COUNT;
    state_ = GAME_PLAYING;
    tempSlotUsed_ = false;
}

void Game::draw() {
    setbkcolor(RGB(30, 100, 50));
    setbkmode(OPAQUE);
    cleardevice();

    layerMgr_.draw(false, animator_.isShuffleAnimating());
    selectSlot_.draw();
    tempSlot_.draw();
    drawItemBar();

    if (state_ == GAME_WIN) drawWinScreen();
    else if (state_ == GAME_LOSE) drawLoseScreen();
    animator_.render();
}

void Game::update(int deltaTime) {
    if (state_ != GAME_PLAYING) return;
    animator_.update(GetTickCount());

    // Check for completed move animations
    int cardId = animator_.getCompletedMoveCardId();
    if (cardId >= 0) {
        // If undo move completed, don't add card back to slot
        if (!animator_.isUndoMoveCompleted()) {
            selectSlot_.addCard(cardId);
            while (tryEliminateMatch());
        }
        animator_.clearCompletedMove();

        layerMgr_.checkAndUnfreezeGroups(&animator_);
    }

    if (layerMgr_.getRemainingCardCount() == 0 && selectSlot_.isEmpty()) {
        handleWin();
    }

    if (selectSlot_.isFull()) {
        bool ok = false;
        int s = selectSlot_.getSize();
        for (int i = 0; i < s && !ok; i++) {
            for (int j = i + 1; j < s && !ok; j++) {
                for (int k = j + 1; k < s; k++) {
                    if (selectSlot_.getCardId(i) == selectSlot_.getCardId(j) &&
                        selectSlot_.getCardId(j) == selectSlot_.getCardId(k)) ok = true;
                }
            }
        }
        if (!ok) handleLose();
    }
}

void Game::drawItemBar() {
    const int bx[] = { 400, 520, 640 };
    const wchar_t* names[] = { L"UNDO", L"SHUFFLE", L"CLEAR" };
    ItemType types[] = { ITEM_UNDO, ITEM_SHUFFLE, ITEM_CLEAR };

    for (int i = 0; i < 3; i++) {
        int x = bx[i], y = 750, w = 80, h = 40;
        bool available = itemCounts_[types[i]] > 0;
        setfillcolor(available ? RGB(80, 80, 120) : RGB(50, 50, 50));
        solidrectangle(x, y, x + w, y + h);
        rectangle(x, y, x + w, y + h);
        settextstyle(14, 0, L"Arial");
        settextcolor(WHITE);
        outtextxy(x + 8, y + 8, names[i]);
        if (available) {
            wchar_t buf[8];
            swprintf(buf, 8, L"x%d", itemCounts_[types[i]]);
            outtextxy(x + 25, y + 26, buf);
        }
    }
}

void Game::drawWinScreen() {
    setfillcolor(RGB(0, 200, 100));
    solidrectangle(400, 300, 800, 500);
    settextcolor(WHITE);
    outtextxy(520, 370, L"YOU WIN");
}
void Game::drawLoseScreen() {
    setfillcolor(RGB(200, 50, 50));
    solidrectangle(400, 300, 800, 500);
    settextcolor(WHITE);
    outtextxy(500, 370, L"GAME OVER");
}

void Game::onMouseClick(int mx, int my) {
    if (state_ != GAME_PLAYING) { init(); return; }

    // Check item button clicks
    const int bx[] = { 400, 520, 640 };
    const int y = 750, w = 80, h = 40;
    for (int i = 0; i < 3; i++) {
        if (mx >= bx[i] && mx <= bx[i] + w && my >= y && my <= y + h) {
            if (i == 0 && itemCounts_[ITEM_UNDO] > 0) {
                // Undo - move last card from slot back to pool
                int slotIdx = selectSlot_.getSize() - 1;
                if (slotIdx >= 0) {
                    int cardId = selectSlot_.getCardId(slotIdx);
                    int fromX = SelectSlot::QUEUE_X + slotIdx * SelectSlot::CARD_W;
                    int fromY = SelectSlot::QUEUE_Y;
                    // Find a valid position in the pool for this card
                    Card* targetCard = layerMgr_.getRandomAvailablePosition();
                    if (targetCard) {
                        animator_.startMove(fromX, fromY, targetCard->pixelX, targetCard->pixelY, cardId, true);
                        selectSlot_.removeAt(slotIdx);
                        targetCard->id = cardId;
                        targetCard->eliminated = false;
                    }
                    itemCounts_[ITEM_UNDO]--;
                }
            } else if (i == 1 && itemCounts_[ITEM_SHUFFLE] > 0) {
                // Shuffle
                layerMgr_.startShuffleWithAnim(animator_);
                itemCounts_[ITEM_SHUFFLE]--;
            } else if (i == 2 && itemCounts_[ITEM_CLEAR] > 0 && !tempSlotUsed_) {
                // Clear - move all cards from slot to temp slot
                while (!selectSlot_.isEmpty()) {
                    int cardId = selectSlot_.getCardId(0);
                    tempSlot_.addCard(cardId);
                    selectSlot_.removeAt(0);
                }
                tempSlot_.setVisible(true);
                tempSlotUsed_ = true;
                itemCounts_[ITEM_CLEAR]--;
            }
            return;
        }
    }

    // Check temp slot clicks
    int tempIdx = tempSlot_.hitTest(mx, my);
    if (tempIdx >= 0 && !tempSlot_.isEmpty()) {
        int cardId = tempSlot_.getCardId(tempIdx);
        int slotIndex = selectSlot_.getSize();
        int slotX = SelectSlot::QUEUE_X + slotIndex * SelectSlot::CARD_W;
        int slotY = SelectSlot::QUEUE_Y;
        int tempTotalH = tempIdx * TempSlot::SLOT_H + (tempIdx > 0 ? (tempIdx - 1) * TempSlot::SLOT_GAP : 0);
        int fromY = 400 - tempSlot_.getTotalHeight() / 2 + tempTotalH;
        animator_.startMove(TempSlot::SLOT_X, fromY, slotX, slotY, cardId);
        tempSlot_.removeAt(tempIdx);
        if (tempSlot_.isEmpty()) {
            tempSlot_.setVisible(false);
        }
        return;
    }

    // Card click - move to slot
    Card* c = layerMgr_.hitTest(mx, my);
    if (c && layerMgr_.canCardBeClicked(c)) {
        int slotIndex = selectSlot_.getSize();
        int slotX = SelectSlot::QUEUE_X + slotIndex * SelectSlot::CARD_W;
        int slotY = SelectSlot::QUEUE_Y;
        animator_.startMove(c->pixelX, c->pixelY, slotX, slotY, c->id);
        layerMgr_.eliminateCard(c);
    }
}

bool Game::tryEliminateMatch() {
    int s = selectSlot_.getSize();
    if (s < 3) return false;
    int id = selectSlot_.getCardId(s - 1);
    for (int i = 0; i < s - 2; i++) {
        for (int j = i + 1; j < s - 1; j++) {
            if (selectSlot_.getCardId(i) == id && selectSlot_.getCardId(j) == id) {
                // Get positions before removing
                int slotW = SelectSlot::CARD_W;
                int baseX = SelectSlot::QUEUE_X;
                int baseY = SelectSlot::QUEUE_Y;

                int x1 = baseX + (s - 1) * slotW;
                int x2 = baseX + j * slotW;
                int x3 = baseX + i * slotW;
                int y = baseY;

                // Start eliminate animations
                static const COLORREF COLORS[PATTERN_COUNT] = {
                    RGB(220, 50, 50), RGB(220, 120, 50), RGB(220, 180, 50), RGB(50, 180, 50),
                    RGB(50, 180, 150), RGB(50, 120, 220), RGB(150, 50, 220), RGB(220, 50, 150),
                    RGB(180, 120, 80), RGB(100, 100, 100), RGB(80, 160, 80), RGB(220, 80, 80),
                    RGB(80, 80, 200), RGB(200, 100, 150), RGB(100, 200, 200), RGB(150, 150, 80),
                };
                COLORREF color = COLORS[id % PATTERN_COUNT];

                animator_.startEliminate(x1, y, color);
                animator_.startEliminate(x2, y, color);
                animator_.startEliminate(x3, y, color);

                selectSlot_.removeAt(s - 1);
                selectSlot_.removeAt(j);
                selectSlot_.removeAt(i);
                return true;
            }
        }
    }
    return false;
}

void Game::handleLose() { state_ = GAME_LOSE; }
void Game::handleWin() { state_ = GAME_WIN; }
bool Game::hasClickableCards() const { return layerMgr_.hasClickableCards(); }
bool Game::needShuffle() const { return !hasClickableCards(); }
Rect Game::getItemButtonRect(ItemType t) const { return { 0,0,0,0 }; }
Rect Game::getRestartButtonRect() const { return { 0,0,0,0 }; }