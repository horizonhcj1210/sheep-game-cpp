#include "../header/Game.h"
#include <QDir>
#include <QUrl>
#include <QFileInfo>
#include <algorithm>
#include <cstdlib>

Game::Game()
    : state_(GAME_MENU), activeItem_(ITEM_COUNT), tempSlotUsed_(false), mouseX_(0), mouseY_(0),
      sheepMigrationActive_(false), sheepMigrationTrigger_(0), sheepMigrationProgress_(0.0f),
      bgmPlayer_(nullptr), bgmAudioOutput_(nullptr) {
    for (int i = 0; i < ITEM_COUNT; i++) {
        itemCounts_[i] = 0;
    }
    initGrass();
    initMenuParticles();
    initFlock();
    initBGM();
    // Start migration animation at program launch
    startSheepMigration(SHEEP_MIGRATION_TRIGGER_START);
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

void Game::draw(QPainter& painter) {
    EasyXWrapper ex(&painter);
    if (state_ == GAME_MENU) {
        drawMenu(painter);
        return;
    }

    ex.setbkcolor(RGB(30, 100, 50));
    ex.setbkmode(OPAQUE);

    // Clear device
    painter.fillRect(QRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT), QColor::fromRgb(30, 100, 50));

    drawBackground(painter);
    drawGrass(painter);
    layerMgr_.draw(painter, false, animator_.isShuffleAnimating());
    selectSlot_.draw(painter);
    tempSlot_.draw(painter);
    drawItemBar(painter);

    if (state_ == GAME_WIN) drawWinScreen(painter);
    else if (state_ == GAME_LOSE) drawLoseScreen(painter);
    animator_.render(painter);
}

void Game::update(int deltaTime) {
    (void)deltaTime; // Not used in this implementation

    // Update sheep migration animation
    if (sheepMigrationActive_) {
        updateSheepMigration(getCurrentTick());
        return;  // Don't update game while migrating
    }

    if (state_ == GAME_MENU) {
        updateFlock(getCurrentTick());
        return;
    }

    if (state_ != GAME_PLAYING) return;
    animator_.update(getCurrentTick());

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

static void drawRoundedRect(QPainter* painter, int x, int y, int w, int h, int r);

void Game::drawItemBar(QPainter& painter) {
    EasyXWrapper ex(&painter);
    const int bx[] = { 400, 520, 640 };
    const wchar_t* names[] = { L"撤销", L"洗牌", L"清除" };
    ItemType types[] = { ITEM_UNDO, ITEM_SHUFFLE, ITEM_CLEAR };

    for (int i = 0; i < 3; i++) {
        int x = bx[i], y = 750, w = 80, h = 40;
        bool available = itemCounts_[types[i]] > 0;

        // Blue-purple gradient for modern look
        COLORREF gradTop = available ? RGB(80, 80, 160) : RGB(50, 50, 90);
        COLORREF gradBottom = available ? RGB(60, 60, 120) : RGB(40, 40, 70);

        // Draw gradient background
        for (int py = y; py < y + h; py++) {
            float t = static_cast<float>(py - y) / h;
            int r = static_cast<int>(lerp(GetRValue(gradTop), GetRValue(gradBottom), t));
            int g = static_cast<int>(lerp(GetGValue(gradTop), GetGValue(gradBottom), t));
            int b = static_cast<int>(lerp(GetBValue(gradTop), GetBValue(gradBottom), t));
            ex.setlinecolor(RGB(r, g, b));
            ex.line(x, py, x + w, py);
        }

        // Draw shadow
        ex.setfillcolor(RGB(15, 15, 30));
        ex.setlinestyle(PS_SOLID, 1);
        drawRoundedRect(&painter, x + 2, y + 2, w, h, 6);

        // Draw rounded rectangle body
        ex.setfillcolor(gradTop);
        ex.setlinecolor(available ? RGB(120, 120, 200) : RGB(70, 70, 100));
        ex.setlinestyle(PS_SOLID, 2);
        drawRoundedRect(&painter, x, y, w, h, 6);

        // Draw text with shadow
        ex.settextstyle(14, 0, L"Microsoft YaHei");
        ex.setbkcolor(gradTop);
        ex.setcolor(WHITE);
        int textW = ex.textwidth(names[i]);
        int textH = ex.textheight(names[i]);
        ex.outtextxy(x + (w - textW) / 2, y + (h - textH) / 2, names[i]);

        if (available) {
            wchar_t buf[8];
            swprintf(buf, 8, L"x%d", itemCounts_[types[i]]);
            ex.setcolor(RGB(200, 200, 255));
            ex.outtextxy(x + w - 28, y + h - 16, buf);
        }
    }
    ex.setlinestyle(PS_SOLID, 1);
}

void Game::drawWinScreen(QPainter& painter) {
    // Semi-transparent dark overlay
    painter.fillRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, QColor(0, 0, 0, 180));

    // Central panel with rounded corners and gradient
    int panelX = 350, panelY = 250, panelW = 500, panelH = 300;

    // Panel shadow
    painter.fillRect(panelX + 5, panelY + 5, panelW, panelH, QColor(0, 50, 30, 100));

    // Panel background - golden green gradient
    QLinearGradient panelGrad(panelX, panelY, panelX, panelY + panelH);
    panelGrad.setColorAt(0, QColor(50, 180, 120));
    panelGrad.setColorAt(1, QColor(30, 140, 80));
    painter.fillRect(panelX, panelY, panelW, panelH, panelGrad);

    // Panel border
    painter.setPen(QPen(QColor(255, 220, 100), 3));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(panelX, panelY, panelW, panelH);

    // Decorative stars/sparkles
    painter.setBrush(QColor(255, 230, 100));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(400, 280, 15, 15);
    painter.drawEllipse(750, 300, 10, 10);
    painter.drawEllipse(420, 480, 12, 12);
    painter.drawEllipse(780, 450, 8, 8);

    // Title: "恭喜通关"
    QFont titleFont("Microsoft YaHei", 42, QFont::Bold);
    painter.setFont(titleFont);
    painter.setPen(QPen(QColor(255, 240, 200), 3));
    painter.drawText(QRect(panelX, panelY + 40, panelW, 70), Qt::AlignCenter, "恭喜通关");

    // Subtitle
    QFont subFont("Microsoft YaHei", 20);
    painter.setFont(subFont);
    painter.setPen(Qt::white);
    painter.drawText(QRect(panelX, panelY + 110, panelW, 40), Qt::AlignCenter, "太棒了！");

    // Button: "再来一局"
    int btnX = panelX + 100, btnY = panelY + 180, btnW = 300, btnH = 60;
    QLinearGradient btnGrad(btnX, btnY, btnX, btnY + btnH);
    btnGrad.setColorAt(0, QColor(255, 220, 80));
    btnGrad.setColorAt(1, QColor(255, 180, 50));
    painter.fillRect(btnX, btnY, btnW, btnH, btnGrad);
    painter.setPen(QPen(QColor(200, 150, 50), 2));
    painter.drawRect(btnX, btnY, btnW, btnH);

    QFont btnFont("Microsoft YaHei", 20, QFont::Bold);
    painter.setFont(btnFont);
    painter.setPen(Qt::white);
    painter.drawText(QRect(btnX, btnY, btnW, btnH), Qt::AlignCenter, "再来一局");
}
void Game::drawLoseScreen(QPainter& painter) {
    // Semi-transparent dark overlay
    painter.fillRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, QColor(0, 0, 0, 180));

    // Central panel
    int panelX = 350, panelY = 250, panelW = 500, panelH = 300;

    // Panel shadow
    painter.fillRect(panelX + 5, panelY + 5, panelW, panelH, QColor(50, 0, 0, 100));

    // Panel background - red/purple gradient
    QLinearGradient panelGrad(panelX, panelY, panelX, panelY + panelH);
    panelGrad.setColorAt(0, QColor(180, 60, 80));
    panelGrad.setColorAt(1, QColor(120, 40, 60));
    painter.fillRect(panelX, panelY, panelW, panelH, panelGrad);

    // Panel border
    painter.setPen(QPen(QColor(255, 150, 180), 3));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(panelX, panelY, panelW, panelH);

    // Decorative elements
    painter.setBrush(QColor(255, 100, 120));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(400, 280, 15, 15);
    painter.drawEllipse(750, 300, 10, 10);

    // Title: "游戏结束"
    QFont titleFont("Microsoft YaHei", 42, QFont::Bold);
    painter.setFont(titleFont);
    painter.setPen(QPen(QColor(255, 220, 230), 3));
    painter.drawText(QRect(panelX, panelY + 40, panelW, 70), Qt::AlignCenter, "游戏结束");

    // Subtitle
    QFont subFont("Microsoft YaHei", 20);
    painter.setFont(subFont);
    painter.setPen(Qt::white);
    painter.drawText(QRect(panelX, panelY + 110, panelW, 40), Qt::AlignCenter, "别灰心，再试一次");

    // Button: "重新挑战"
    int btnX = panelX + 100, btnY = panelY + 180, btnW = 300, btnH = 60;
    QLinearGradient btnGrad(btnX, btnY, btnX, btnY + btnH);
    btnGrad.setColorAt(0, QColor(220, 100, 120));
    btnGrad.setColorAt(1, QColor(180, 70, 90));
    painter.fillRect(btnX, btnY, btnW, btnH, btnGrad);
    painter.setPen(QPen(QColor(150, 80, 100), 2));
    painter.drawRect(btnX, btnY, btnW, btnH);

    QFont btnFont("Microsoft YaHei", 20, QFont::Bold);
    painter.setFont(btnFont);
    painter.setPen(Qt::white);
    painter.drawText(QRect(btnX, btnY, btnW, btnH), Qt::AlignCenter, "重新挑战");
}

void Game::onMouseClick(int mx, int my) {
    if (state_ == GAME_MENU) {
        Rect btn = getStartButtonRect();
        if (mx >= btn.x && mx <= btn.x + btn.w && my >= btn.y && my <= btn.y + btn.h) {
            // Start migration animation, then game
            startSheepMigration(SHEEP_MIGRATION_TRIGGER_GAME);
            return;
        }
        return;
    }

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

void Game::drawBackground(QPainter& painter) {
    EasyXWrapper ex(&painter);
    ex.setbkcolor(RGB(144, 238, 144));
    ex.setbkmode(OPAQUE);
    ex.cleardevice();

    int w = WINDOW_WIDTH;
    int h = WINDOW_HEIGHT;
    for (int y = 0; y < h; y++) {
        int r = (int)lerp(144.0f, 180.0f, (float)y / h);
        int g = (int)lerp(238.0f, 200.0f, (float)y / h);
        int b = (int)lerp(144.0f, 144.0f, (float)y / h);
        ex.setlinecolor(RGB(r, g, b));
        ex.line(0, y, w, y);
    }
}

void Game::initGrass() {
    grasses_.clear();
    grasses_.reserve(GRASS_BLADE_COUNT);

    for (int i = 0; i < GRASS_BLADE_COUNT; i++) {
        GrassBlade blade;
        blade.x = static_cast<float>(rand() % WINDOW_WIDTH);
        blade.y = static_cast<float>(WINDOW_HEIGHT - 20 - rand() % 100);
        blade.height = 8.0f + static_cast<float>(rand() % 12);
        blade.phase = static_cast<float>(rand() % 628) / 100.0f;
        blade.speed = static_cast<float>(rand() % 100) / 100.0f;
        blade.layer = rand() % 3;

        int r = 40 + blade.layer * 20 + rand() % 20;
        int g = 100 + blade.layer * 40 + rand() % 40;
        int b = 40 + blade.layer * 10 + rand() % 20;
        blade.color = RGB(r, g, b);

        grasses_.push_back(blade);
    }
}

void Game::drawGrass(QPainter& painter) const {
    quint64 t = getCurrentTick();
    float time = t / 1000.0f;

    // Three color layers
    const QColor COLORS[3] = {
        QColor(50, 120, 50),   // Back - darker
        QColor(70, 150, 70),    // Mid
        QColor(90, 180, 90)     // Front - brightest
    };

    // Calculate evenly spaced positions
    int grassPerRow = 15;  // 15 blades per row
    int rows = GRASS_BLADE_COUNT / grassPerRow;  // ~12 rows

    painter.setRenderHint(QPainter::Antialiasing);

    for (int layer = 0; layer < 3; layer++) {
        painter.setPen(QPen(COLORS[layer], 2.5));  // Thick 2.5px lines

        for (int i = 0; i < grassPerRow; i++) {
            for (int row = 0; row < rows; row++) {
                // Evenly distributed using modulo arithmetic
                float x = (i * (WINDOW_WIDTH / grassPerRow)) + (row % 3) * 20;
                float y = WINDOW_HEIGHT - 30 - row * 8;

                // Wind sway
                float sway = sinf(time * 2.0f + i * 0.5f + row * 0.3f) * 4.0f;

                // Simple line grass (no triangle)
                painter.drawLine(QPointF(x, y),
                               QPointF(x + sway, y - 15 - layer * 3));
            }
        }
    }
}

void Game::initMenuParticles() {
    menuParticles_.clear();
    const int PARTICLE_COUNT = 30;
    for (int i = 0; i < PARTICLE_COUNT; i++) {
        MenuParticle p;
        p.x = static_cast<float>(rand() % WINDOW_WIDTH);
        p.y = static_cast<float>(rand() % WINDOW_HEIGHT);
        p.size = 3.0f + static_cast<float>(rand() % 8);
        p.speed = 15.0f + static_cast<float>(rand() % 25);
        p.alpha = 0.2f + static_cast<float>(rand() % 40) / 100.0f;
        p.alphaSpeed = 0.3f + static_cast<float>(rand() % 20) / 100.0f;
        p.colorType = rand() % 3;
        menuParticles_.push_back(p);
    }
}

void Game::drawMenuBackground(QPainter& painter) {
    EasyXWrapper ex(&painter);
    quint64 t = getCurrentTick();
    float time = t / 1000.0f;

    int w = WINDOW_WIDTH;
    int h = WINDOW_HEIGHT;

    // Vibrant sunset/sunrise gradient sky
    for (int y = 0; y < h; y++) {
        float t = static_cast<float>(y) / h;
        float wave = sinf(time * 0.3f + t * 3.0f) * 0.03f;
        t = clamp(t + wave, 0.0f, 1.0f);

        int r = static_cast<int>(lerp(135.0f, 200.0f, t));
        int g = static_cast<int>(lerp(200.0f, 240.0f, t));
        int b = static_cast<int>(lerp(140.0f, 230.0f, t));
        ex.setlinecolor(RGB(r, g, b));
        ex.line(0, y, w, y);
    }

    // Soft gradient clouds with more vibrant colors
    painter.setBrush(QColor(255, 255, 255, 30));
    painter.setPen(Qt::NoPen);

    for (int i = 0; i < 4; i++) {
        float cx = 150 + i * 300;
        float cy = 80 + sinf(time * 0.5f + i * 2.0f) * 20;
        painter.drawEllipse(static_cast<int>(cx), static_cast<int>(cy), 120, 50);
        painter.drawEllipse(static_cast<int>(cx - 40), static_cast<int>(cy + 15), 80, 35);
        painter.drawEllipse(static_cast<int>(cx + 50), static_cast<int>(cy + 10), 70, 30);
    }
}

void Game::drawMenuParticles(QPainter& painter) {
    EasyXWrapper ex(&painter);
    quint64 t = getCurrentTick();
    float time = t / 1000.0f;

    for (auto& p : menuParticles_) {
        p.y -= p.speed * 0.016f;
        p.alpha += p.alphaSpeed * 0.016f;

        if (p.alpha > 0.7f) p.alphaSpeed = -abs(p.alphaSpeed);
        if (p.alpha < 0.1f || p.y < -20) {
            p.y = static_cast<float>(WINDOW_HEIGHT + 20);
            p.x = static_cast<float>(rand() % WINDOW_WIDTH);
            p.alpha = 0.2f;
            p.alphaSpeed = 0.3f + static_cast<float>(rand() % 20) / 100.0f;
        }

        int alpha = static_cast<int>(p.alpha * 255);
        COLORREF col;
        switch (p.colorType) {
            case 0: col = RGB(255, 255, 255); break;
            case 1: col = RGB(200, 255, 200); break;
            case 2: col = RGB(255, 250, 200); break;
            default: col = RGB(255, 255, 255);
        }

        ex.setfillcolor(col);
        ex.setlinecolor(col);
        int radius = static_cast<int>(p.size);
        ex.fillellipse(static_cast<int>(p.x), static_cast<int>(p.y), radius, radius);
    }
}

void Game::drawMenuTitle(QPainter& painter) {
    EasyXWrapper ex(&painter);
    quint64 t = getCurrentTick();
    float time = t / 1000.0f;

    float floatOffset = sinf(time * 2.1f) * 8.0f;
    int titleY = 120 + static_cast<int>(floatOffset);

    // Glow effect behind title
    for (int g = 8; g >= 0; g--) {
        int alpha = 30 - g * 3;
        ex.setbkmode(TRANSPARENT);
        ex.settextstyle(72, 0, L"Arial");
        QPen pen(QColor(255, 215, 0, alpha));
        pen.setWidth(g * 4);
        painter.setPen(pen);
        painter.drawText(300, titleY, 600, 100, Qt::AlignCenter | Qt::AlignTop, QString::fromWCharArray(L"Sheep Sheep"));
    }

    // Shadow
    ex.setbkmode(TRANSPARENT);
    ex.settextstyle(72, 0, L"Arial");
    ex.setfillcolor(RGB(0, 80, 0));
    painter.drawText(303, titleY + 3, 600, 100, Qt::AlignCenter | Qt::AlignTop, QString::fromWCharArray(L"Sheep Sheep"));

    // Gold title
    ex.setfillcolor(RGB(255, 215, 0));
    painter.drawText(300, titleY, 600, 100, Qt::AlignCenter | Qt::AlignTop, QString::fromWCharArray(L"Sheep Sheep"));

    // White text
    ex.setfillcolor(WHITE);
    painter.drawText(300, titleY, 600, 100, Qt::AlignCenter | Qt::AlignTop, QString::fromWCharArray(L"Sheep Sheep"));

    ex.settextstyle(24, 0, L"Arial");
    ex.setfillcolor(RGB(180, 180, 180));
    painter.drawText(300, titleY + 90, 600, 40, Qt::AlignCenter | Qt::AlignTop, QString::fromWCharArray(L"A Puzzle Game"));
}

static void drawRoundedRect(QPainter* painter, int x, int y, int w, int h, int r) {
    if (w <= 0 || h <= 0) return;
    QPolygon poly;
    // Top edge (left of top-right corner)
    poly.push_back(QPoint(x + r, y));
    poly.push_back(QPoint(x + w - r, y));
    // Top-right corner
    poly.push_back(QPoint(x + w - r, y));
    poly.push_back(QPoint(x + w, y + r));
    // Right edge (above bottom-right corner)
    poly.push_back(QPoint(x + w, y + r));
    poly.push_back(QPoint(x + w, y + h - r));
    // Bottom-right corner
    poly.push_back(QPoint(x + w, y + h - r));
    poly.push_back(QPoint(x + w - r, y + h));
    // Bottom edge (right of bottom-left corner)
    poly.push_back(QPoint(x + w - r, y + h));
    poly.push_back(QPoint(x + r, y + h));
    // Bottom-left corner
    poly.push_back(QPoint(x + r, y + h));
    poly.push_back(QPoint(x, y + h - r));
    // Left edge (below top-left corner)
    poly.push_back(QPoint(x, y + h - r));
    poly.push_back(QPoint(x, y + r));
    // Top-left corner
    poly.push_back(QPoint(x, y + r));
    poly.push_back(QPoint(x + r, y));
    painter->drawPolygon(poly);
}

void Game::drawMenuButtons(QPainter& painter) {
    Rect btn = getStartButtonRect();
    bool hover = isMouseOverStartButton();

    float scale = hover ? 1.08f : 1.0f;
    int btnW = static_cast<int>(btn.w * scale);
    int btnH = static_cast<int>(btn.h * scale);
    int btnX = btn.x - (btnW - btn.w) / 2;
    int btnY = btn.y - (btnH - btn.h) / 2;

    // Outer glow (golden)
    if (hover) {
        for (int i = 4; i >= 0; i--) {
            int offset = i * 5;
            painter.setPen(QPen(QColor(255, 200, 50, 30 - i * 5), 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(btnX - offset, btnY - offset,
                                  btnW + offset * 2, btnH + offset * 2, 12, 12);
        }
    }

    // Button body - golden gradient
    QLinearGradient grad(btnX, btnY, btnX, btnY + btnH);
    if (hover) {
        grad.setColorAt(0, QColor(255, 220, 80));
        grad.setColorAt(0.5, QColor(255, 200, 50));
        grad.setColorAt(1, QColor(255, 180, 30));
    } else {
        grad.setColorAt(0, QColor(255, 200, 60));
        grad.setColorAt(1, QColor(255, 160, 30));
    }

    painter.setBrush(grad);
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(btnX, btnY, btnW, btnH, 10, 10);

    // Border
    painter.setPen(QPen(hover ? QColor(255, 240, 150) : QColor(200, 150, 50), 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(btnX, btnY, btnW, btnH, 10, 10);

    // Text - "开始游戏"
    QFont font("Microsoft YaHei", 22, QFont::Bold);
    painter.setFont(font);
    painter.setPen(Qt::white);
    painter.drawText(QRect(btnX, btnY, btnW, btnH), Qt::AlignCenter, "开始游戏");
}

void Game::drawMenuGrass(QPainter& painter) {
    EasyXWrapper ex(&painter);
    quint64 t = getCurrentTick();
    float time = t / 1000.0f;

    const int GRASS_COUNT = 100;
    const int GROUND_Y = 750;

    for (int i = 0; i < GRASS_COUNT; i++) {
        int baseX = -30 + i * 14 + (i / 8) * 5;
        float phase = i * 0.5f;
        float sway = sinf(time * 2.0f + phase) * 5.0f;

        float height = 10.0f + (i % 4) * 3.0f;
        int tipX = baseX + static_cast<int>(sway);
        int tipY = GROUND_Y - static_cast<int>(height);

        int layer = i % 3;
        int r = 50 + layer * 25 + (i % 3) * 10;
        int g = 130 + layer * 30 + (i % 4) * 15;
        int b = 45 + layer * 10 + (i % 2) * 5;

        ex.setlinecolor(RGB(r, g, b));
        ex.setlinestyle(PS_SOLID, 1);
        ex.line(baseX, GROUND_Y, tipX, tipY);

        ex.setfillcolor(RGB(r, g, b));
        QPoint pts[3] = {
            QPoint(tipX, tipY),
            QPoint(tipX - 2, tipY + 3),
            QPoint(tipX + 2, tipY + 3)
        };
        ex.setlinestyle(PS_SOLID, 1);
        ex.polygon(pts, 3);
    }
    ex.setlinestyle(PS_SOLID, 1);
}

void Game::drawMenu(QPainter& painter) {
    // If migration active, draw it instead of static menu
    if (sheepMigrationActive_) {
        drawMenuBackground(painter);
        drawSheepMigration(painter);
        return;
    }

    // Normal menu drawing
    drawMenuBackground(painter);
    drawSheepFlock(painter);     // Sheep behind grass
    drawMenuParticles(painter);
    drawMenuTitle(painter);
    drawMenuButtons(painter);
    drawMenuGrass(painter);      // Grass in front
}

bool Game::isMouseOverStartButton() const {
    Rect btn = getStartButtonRect();
    return mouseX_ >= btn.x && mouseX_ <= btn.x + btn.w &&
           mouseY_ >= btn.y && mouseY_ <= btn.y + btn.h;
}

void Game::initFlock() {
    flock_.clear();
    flock_.reserve(SHEEP_FLOCK_COUNT);

    for (int i = 0; i < SHEEP_FLOCK_COUNT; i++) {
        Sheep s;
        s.layer = rand() % SHEEP_LAYER_COUNT;
        s.x = static_cast<float>(SHEEP_SPAWN_X + rand() % 1400);
        s.y = static_cast<float>(SHEEP_GROUND_Y_BASE - s.layer * 30 + rand() % 20);
        s.speed = SHEEP_BASE_SPEED * SHEEP_LAYER_SPEED_MULT[s.layer] * (0.8f + static_cast<float>(rand() % 40) / 100.0f);
        s.bobPhase = static_cast<float>(rand() % 628) / 100.0f;
        s.legPhase = static_cast<float>(rand() % 628) / 100.0f;
        s.tailPhase = static_cast<float>(rand() % 628) / 100.0f;
        s.scale = 0.7f + s.layer * 0.15f + static_cast<float>(rand() % 20) / 100.0f;
        s.facingRight = (rand() % 2) == 0;
        s.idleTimer = 0.0f;
        s.isIdle = false;
        s.idleDuration = SHEEP_IDLE_MIN_DURATION + static_cast<float>(rand() % 100) / 100.0f * (SHEEP_IDLE_MAX_DURATION - SHEEP_IDLE_MIN_DURATION);
        flock_.push_back(s);
    }
    lastFlockUpdate_ = getCurrentTick();
}

void Game::updateFlock(quint64 currentTime) {
    float dt = (currentTime - lastFlockUpdate_) / 1000.0f;
    lastFlockUpdate_ = currentTime;

    for (auto& s : flock_) {
        // Idle behavior
        if (s.isIdle) {
            s.idleTimer += dt;
            if (s.idleTimer >= s.idleDuration) {
                s.isIdle = false;
                s.idleTimer = 0.0f;
                s.idleDuration = SHEEP_IDLE_MIN_DURATION + static_cast<float>(rand() % 100) / 100.0f * (SHEEP_IDLE_MAX_DURATION - SHEEP_IDLE_MIN_DURATION);
            }
            continue;
        }

        // Chance to become idle
        if (static_cast<float>(rand()) / RAND_MAX < SHEEP_IDLE_CHANCE) {
            s.isIdle = true;
            s.idleTimer = 0.0f;
            continue;
        }

        // Move sheep
        s.x += s.speed * dt;
        if (!s.facingRight) {
            s.x -= s.speed * dt * 2.0f;  // Move left faster
        }

        // Respawn if off screen
        if (s.x > SHEEP_DESPAWN_X || s.x < -200) {
            s.x = static_cast<float>(SHEEP_SPAWN_X);
            s.layer = rand() % SHEEP_LAYER_COUNT;
            s.y = static_cast<float>(SHEEP_GROUND_Y_BASE - s.layer * 30 + rand() % 20);
            s.speed = SHEEP_BASE_SPEED * SHEEP_LAYER_SPEED_MULT[s.layer] * (0.8f + static_cast<float>(rand() % 40) / 100.0f);
            s.scale = 0.7f + s.layer * 0.15f + static_cast<float>(rand() % 20) / 100.0f;
            s.facingRight = true;
        }

        // Update animation phases
        s.bobPhase += SHEEP_BOB_SPEED * dt;
        s.legPhase += SHEEP_LEG_SPEED * dt;
        s.tailPhase += SHEEP_TAIL_WAG_SPEED * dt;
    }
}

void Game::drawSheepFlock(QPainter& painter) {
    // Sort by layer (back to front)
    std::vector<Sheep*> sortedSheep;
    sortedSheep.reserve(flock_.size());
    for (auto& s : flock_) {
        sortedSheep.push_back(&s);
    }
    std::sort(sortedSheep.begin(), sortedSheep.end(), [](const Sheep* a, const Sheep* b) {
        return a->layer < b->layer;
    });

    for (const auto* s : sortedSheep) {
        drawSingleSheep(painter, *s);
    }
}

void Game::drawSingleSheep(QPainter& painter, const Sheep& s, float alpha) {
    painter.save();

    // Apply alpha to the painter if needed
    if (alpha < 1.0f) {
        painter.setOpacity(alpha);
    }

    float bobOffset = sinf(s.bobPhase) * SHEEP_BOB_AMPLITUDE;
    painter.translate(static_cast<int>(s.x), static_cast<int>(s.y + bobOffset));
    painter.scale(s.scale, s.scale);

    if (!s.facingRight) {
        painter.scale(-1, 1);
        painter.translate(-40, 0);
    }

    // Body (wool texture) - main fluffy body
    painter.setBrush(QColor(250, 248, 245));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(0, -25, 40, 30);

    // Wool texture dots
    painter.setBrush(QColor(220, 215, 210));
    painter.drawEllipse(5, -22, 6, 5);
    painter.drawEllipse(15, -20, 5, 4);
    painter.drawEllipse(25, -22, 6, 5);
    painter.drawEllipse(10, -15, 5, 4);
    painter.drawEllipse(20, -14, 5, 4);
    painter.drawEllipse(30, -18, 5, 4);

    // Head
    painter.setBrush(QColor(80, 70, 60));
    painter.drawEllipse(35, -30, 15, 12);

    // Eye (white)
    painter.setBrush(Qt::white);
    painter.drawEllipse(42, -28, 4, 4);
    // Pupil
    painter.setBrush(Qt::black);
    painter.drawEllipse(44, -28, 2, 2);

    // Ear
    painter.setBrush(QColor(70, 60, 50));
    painter.drawEllipse(36, -34, 5, 4);

    // Legs (animated)
    painter.setPen(QPen(QColor(60, 50, 40), 2));
    float legSwing = sinf(s.legPhase) * 4.0f;
    float legSwing2 = sinf(s.legPhase + 3.14159f) * 4.0f;

    // Front legs
    painter.drawLine(28, -5, 30 + static_cast<int>(legSwing), 8);
    painter.drawLine(33, -5, 35 + static_cast<int>(legSwing2), 8);
    // Back legs
    painter.drawLine(8, -5, 6 + static_cast<int>(legSwing2), 8);
    painter.drawLine(13, -5, 11 + static_cast<int>(legSwing), 8);

    // Tail (wags)
    float tailWag = sinf(s.tailPhase) * 3.0f;
    painter.setBrush(QColor(250, 248, 245));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(-5 + static_cast<int>(tailWag), -18, 7, 7);

    painter.restore();
}

// ============================================================================
// Sheep Migration Animation Implementation
// ============================================================================

void Game::startSheepMigration(int trigger) {
    sheepMigrationActive_ = true;
    sheepMigrationTrigger_ = trigger;
    sheepMigrationStartTime_ = getCurrentTick();
    sheepMigrationProgress_ = 0.0f;

    // Initialize 360 sheep spread across ENTIRE screen
    migrationFlock_.clear();
    for (int i = 0; i < SHEEP_MIGRATION_COUNT; i++) {
        Sheep s;
        s.x = -100.0f - (i * 3.0f);  // Spread from left edge, closer spacing
        s.y = rand() % 700;  // Random Y across entire screen (0-700), no gaps
        s.layer = rand() % SHEEP_MIGRATION_LAYERS;
        s.speed = SHEEP_MIGRATION_SPEED * (0.7f + (s.layer * 0.15f));
        s.bobPhase = static_cast<float>(rand() % 628) / 100.0f;
        s.legPhase = static_cast<float>(rand() % 628) / 100.0f;
        s.tailPhase = static_cast<float>(rand() % 628) / 100.0f;
        s.scale = 0.5f + s.layer * 0.2f;  // Back=small, front=big
        s.facingRight = true;
        s.isIdle = false;
        s.idleTimer = 0.0f;
        s.idleDuration = 0.0f;
        migrationFlock_.push_back(s);
    }
}

void Game::updateSheepMigration(quint64 currentTime) {
    if (!sheepMigrationActive_) return;

    // Update progress
    float elapsed = (currentTime - sheepMigrationStartTime_) / 1000.0f;
    sheepMigrationProgress_ = elapsed / SHEEP_MIGRATION_DURATION;

    // Update each sheep position
    for (auto& s : migrationFlock_) {
        s.x += s.speed / 60.0f;  // Move right
        s.bobPhase += SHEEP_BOB_SPEED / 60.0f;
        s.legPhase += SHEEP_LEG_SPEED / 60.0f;
        s.tailPhase += SHEEP_TAIL_WAG_SPEED / 60.0f;
    }

    // Check if migration complete
    if (sheepMigrationProgress_ >= 1.0f) {
        sheepMigrationActive_ = false;

        // If triggered for game start, now init the game
        if (sheepMigrationTrigger_ == SHEEP_MIGRATION_TRIGGER_GAME) {
            init();  // Start the actual game
            playBGM();  // Start background music
        }
    }
}

void Game::drawSheepMigration(QPainter& painter) {
    if (!sheepMigrationActive_) return;

    // Optimized: With only 3 layers, draw by layer bucket instead of sorting
    // This avoids O(n log n) sort - instead we just iterate 3 times
    const float fadeStart = 0.8f;
    float alpha = 1.0f;

    for (int layer = 0; layer < SHEEP_MIGRATION_LAYERS; layer++) {
        for (const auto& s : migrationFlock_) {
            if (s.layer != layer) continue;

            // Fade out in last 20%
            if (sheepMigrationProgress_ > fadeStart) {
                alpha = 1.0f - (sheepMigrationProgress_ - fadeStart) / (1.0f - fadeStart);
            } else {
                alpha = 1.0f;
            }

            drawSingleSheep(painter, s, alpha);
        }
    }
}

void Game::initBGM() {
    bgmAudioOutput_ = new QAudioOutput(nullptr);
    bgmPlayer_ = new QMediaPlayer(nullptr);
    bgmPlayer_->setAudioOutput(bgmAudioOutput_);

    // Build path using native separators
    QString musicPath = QDir::toNativeSeparators(
        "C:/Users/Chunjie Hao/source/repos/sheep/sheep/视频转音频小程序-音频20260507193449(1).mp3"
    );

    // Verify file exists
    QFileInfo fileInfo(musicPath);
    if (fileInfo.exists()) {
        qDebug() << "Music file found:" << musicPath;
        bgmPlayer_->setSource(QUrl::fromLocalFile(musicPath));
        bgmPlayer_->setLoops(QMediaPlayer::Infinite);
        bgmAudioOutput_->setVolume(0.5f);
    } else {
        qDebug() << "Music file NOT found:" << musicPath;
        qDebug() << "Check if file exists:" << QFileInfo::exists(musicPath);
    }

    // Start playback - setSource() does NOT start playback in Qt6, must call play()
    bgmPlayer_->play();
}

void Game::playBGM() {
    if (bgmPlayer_) {
        bgmPlayer_->play();
    }
}