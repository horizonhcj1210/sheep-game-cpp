#pragma once

#include <QtWidgets>
#include <QPainter>
#include <QColor>
#include <QFont>
#include <QPen>
#include <QBrush>
#include <QRect>
#include <QPoint>
#include <QPolygon>
#include <QElapsedTimer>

// ============================================================================
// EasyX Compatibility Types - mapped to Qt
// ============================================================================
using COLORREF = QRgb;
inline COLORREF RGB(int r, int g, int b) { return qRgb(r, g, b); }
inline int GetRValue(COLORREF c) { return qRed(c); }
inline int GetGValue(COLORREF c) { return qGreen(c); }
inline int GetBValue(COLORREF c) { return qBlue(c); }
inline COLORREF GetColor(QColor c) { return c.rgb(); }

#define WHITE QRgb(0xFFFFFF)
#define BLACK QRgb(0x000000)

// EasyX-compatible constants
constexpr int SOLID_FILL = 1;
constexpr int PS_SOLID  = 0;
constexpr int PS_DASH   = 1;
constexpr int PS_DOT    = 2;
constexpr int OPAQUE    = 0;
constexpr int TRANSPARENT = 1;
constexpr int SHOWCONSOLE  = 0;

// Global timer for isFlashing and getCurrentTick
inline quint64 getCurrentTick() { return QDateTime::currentMSecsSinceEpoch(); }
inline bool isFlashing(int intervalMs = 200) {
    quint64 t = getCurrentTick();
    return (t % (static_cast<quint64>(intervalMs) * 2)) < static_cast<quint64>(intervalMs);
}

// ============================================================================
// Window and Game Constants
// ============================================================================
constexpr int WINDOW_WIDTH = 1200;
constexpr int WINDOW_HEIGHT = 800;
constexpr int TARGET_FPS = 60;
constexpr int FRAME_TIME = 1000 / TARGET_FPS;

constexpr int CARD_WIDTH = 80;
constexpr int CARD_HEIGHT = 80;

constexpr int LAYER_COUNT = 6;
constexpr int MAX_STACK = 7;
constexpr int PATTERN_COUNT = 16;
constexpr int PATTERN_PER_LEVEL_MIN = 12;
constexpr int PATTERN_PER_LEVEL_MAX = 12;
constexpr int MATCH_COUNT = 3;

constexpr int LAYER_CARD_COUNTS[LAYER_COUNT] = {
    64, 49, 64, 49, 64, 49
};
constexpr int PLAY_AREA_CARD_COUNT = 339;
constexpr int TOTAL_CARD_COUNT = 339;

constexpr int POOL_MAX = 7;
constexpr int SLOT_COUNT = 3;
constexpr int SELECT_QUEUE_SIZE = 7;

enum CardShape { SHAPE_NORMAL = 0 };
enum CoverageType {
    COV_FULL = 0, COV_LEFT_HALF, COV_RIGHT_HALF,
    COV_TOP_HALF, COV_BOTTOM_HALF, COV_TOP_LEFT_QUARTER,
    COV_TOP_RIGHT_QUARTER, COV_BOTTOM_LEFT_QUARTER, COV_BOTTOM_RIGHT_QUARTER,
    COVERAGE_TYPE_COUNT
};

enum CardState { CARD_NORMAL = 0, CARD_COVERED, CARD_SELECTED, CARD_ELIMINATED };
enum CardFace { FACE_FRONT = 0, FACE_BACK };

// 游戏状态机：5种状态，根据状态决定渲染和逻辑
enum GameState {
    GAME_MENU = 0,     // 主菜单状态
    GAME_PLAYING = 1,  // 游戏进行中
    GAME_WIN,          // 通关胜利
    GAME_LOSE,         // 游戏失败
    GAME_SETTINGS      // 设置弹窗
};

enum ItemType {
    ITEM_UNDO = 0, ITEM_SHUFFLE, ITEM_CLEAR, ITEM_UNFREEZE, ITEM_COUNT
};

constexpr int ITEM_UNDO_COUNT = 1;
constexpr int ITEM_SHUFFLE_COUNT = 1;
constexpr int ITEM_CLEAR_COUNT = 1;
constexpr int ITEM_UNFREEZE_COUNT = 1;

constexpr float BRIGHTNESS_COVERED = 0.45f;
const COLORREF SELECTED_BORDER_COLOR = qRgb(255, 0, 0);
constexpr int SELECTED_BORDER_WIDTH = 3;
const COLORREF WARNING_COLOR = qRgb(255, 0, 0);

constexpr float HOVER_FLOAT_OFFSET = 5.0f;
constexpr float HOVER_SCALE = 1.05f;
constexpr float SELECTED_FLOAT_OFFSET = 8.0f;
constexpr float SELECTED_SCALE = 1.1f;

constexpr int ANIM_ELIMINATE_GATHER = 100;
constexpr int ANIM_ELIMINATE_ZOOM = 100;
constexpr int ANIM_ELIMINATE_SPIN = 300;
constexpr int ANIM_ELIMINATE_FADE = 100;
constexpr int ANIM_ELIMINATE_TOTAL = 280;

constexpr int ANIM_MOVE_DURATION = 200;
constexpr int ANIM_FLIP_DURATION = 100;
constexpr int ANIM_SHUFFLE_DURATION = 1200;  // Vortex takes 1.2 seconds total
constexpr float VORTEX_INWARD_DURATION = 0.4f;  // Phase 1: 0-40% cards spiral inward
constexpr float VORTEX_SPIN_DURATION = 0.35f;    // Phase 2: 40-75% cards spin in vortex
constexpr float VORTEX_OUTWARD_DURATION = 0.25f; // Phase 3: 75-100% cards fly to new positions
constexpr int ANIM_SELECT_DURATION = 50;
constexpr int ANIM_WARNING_INTERVAL = 200;
constexpr int ANIM_SHAKE_DURATION = 30;

constexpr int CARD_RANDOM_OFFSET_MIN = 0;
constexpr int CARD_RANDOM_OFFSET_MAX = 0;
constexpr int LAYER_OFFSET_DELTA = 15;

constexpr int FROZEN_CARDS_PER_LAYER = 8;
constexpr int FROZEN_LAYER_COUNT = 6;
constexpr int ICE_SHATTER_DURATION = 180;
constexpr int ICE_PARTICLE_COUNT = 30;
const COLORREF ICE_COLOR = qRgb(150, 200, 255);
const COLORREF ICE_EDGE_COLOR = qRgb(100, 150, 255);

constexpr int GRASS_BLADE_COUNT = 180;

struct GrassBlade {
    float x, y;
    float height;
    float phase;
    float speed;
    int layer;
    COLORREF color;
};

// ============================================================================
// Sheep Flock (Menu Animation)
// ============================================================================
constexpr int SHEEP_FLOCK_COUNT = 12;
constexpr int SHEEP_LAYER_COUNT = 3;
constexpr float SHEEP_BASE_SPEED = 80.0f;
constexpr float SHEEP_LAYER_SPEED_MULT[SHEEP_LAYER_COUNT] = {0.4f, 0.7f, 1.0f};
constexpr int SHEEP_SPAWN_X = -120;
constexpr int SHEEP_DESPAWN_X = 1250;
constexpr int SHEEP_GROUND_Y_BASE = 680;
constexpr float SHEEP_BOB_AMPLITUDE = 4.0f;
constexpr float SHEEP_BOB_SPEED = 8.0f;
constexpr float SHEEP_LEG_SPEED = 15.0f;
constexpr float SHEEP_TAIL_WAG_SPEED = 10.0f;
constexpr float SHEEP_IDLE_CHANCE = 0.002f;
constexpr float SHEEP_IDLE_MIN_DURATION = 1.0f;
constexpr float SHEEP_IDLE_MAX_DURATION = 3.0f;

struct Sheep {
    float x, y;
    int layer;
    float speed;
    float bobPhase, legPhase, tailPhase;
    float scale;
    bool facingRight;
    float idleTimer;
    bool isIdle;
    float idleDuration;
};

// ============================================================================
// Sheep Migration Animation Constants
// ============================================================================
constexpr int SHEEP_MIGRATION_COUNT = 49;    // 49 sheep (7x7)
constexpr int SHEEP_MIGRATION_LAYERS = 3;     // 3 parallax layers
constexpr float SHEEP_MIGRATION_SPEED = 400.0f; // Pixels per second
constexpr int SHEEP_MIGRATION_TRIGGER_START = 1; // Trigger at menu show
constexpr int SHEEP_MIGRATION_TRIGGER_GAME = 2;  // Trigger at game start
constexpr float SHEEP_MIGRATION_DURATION = 4.0f; // 4 seconds total

// ============================================================================
// Premium Animation Constants
// ============================================================================
constexpr float TRAUMA_DECAY = 0.8f;
constexpr float SHAKE_INTENSITY = 8.0f;
constexpr float PARTICLE_FADE_RATE = 1.5f;
constexpr float PARTICLE_GRAVITY = 0.15f;
constexpr float PARTICLE_AIR_RESISTANCE = 0.97f;

constexpr int ELIMINATE_PARTICLE_COUNT = 30;
constexpr int ELIMINATE_SPARKLE_COUNT = 20;
constexpr int ELIMINATE_DEBRIS_COUNT = 8;

// ============================================================================
// Ice/Frozen Card Constants
// ============================================================================
constexpr int ICE_CRYSTAL_COUNT = 12;
constexpr int ICE_SNOWFLAKE_POINTS = 6;
constexpr float ICE_SPREAD_SPEED = 2.0f;
constexpr float ICE_SHIMMER_SPEED = 2.5f;
constexpr float ICE_CRACK_PROBABILITY = 0.3f;

const COLORREF ICE_CORE_COLOR = qRgb(200, 230, 255);
const COLORREF ICE_CRYSTAL_COLOR = qRgb(180, 220, 255);
const COLORREF ICE_SHIMMER_COLOR = qRgb(255, 255, 255);
const COLORREF ICE_CRACK_COLOR = qRgb(80, 120, 180);

// ============================================================================
// SelectSlot Premium UI Constants
// ============================================================================
constexpr float SLOT_HOVER_SCALE = 1.08f;
constexpr float SLOT_SCALE_SPEED = 8.0f;
constexpr float SLOT_GLOW_DURATION = 600.0f;
constexpr float SLOT_GLOW_INTENSITY = 0.8f;
constexpr int SLOT_GLASS_ALPHA = 40;
constexpr int SLOT_SHIMMER_ALPHA = 30;

const COLORREF SLOT_GLASS_COLOR = qRgb(180, 210, 230);
const COLORREF SLOT_MATCH_GLOW = qRgb(255, 215, 0);
const COLORREF SLOT_PREMIUM_BORDER = qRgb(100, 140, 180);

const COLORREF GRASS_COLOR_BACK = qRgb(40, 100, 40);
const COLORREF GRASS_COLOR_MID = qRgb(60, 140, 60);
const COLORREF GRASS_COLOR_FRONT = qRgb(80, 180, 80);

struct Rect {
    int x, y, w, h;
    int left()   const { return x; }
    int top()    const { return y; }
    int right()  const { return x + w; }
    int bottom() const { return y + h; }
    bool contains(int px, int py) const {
        return px >= left() && px <= right() && py >= top() && py <= bottom();
    }
    bool intersects(const Rect& other) const {
        return !(right() < other.left() || left() > other.right() || bottom() < other.top() || top() > other.bottom());
    }
};

// ============================================================================
// Utility Functions
// ============================================================================
inline int randomInt(int minVal, int maxVal) {
    return minVal + rand() % (maxVal - minVal + 1);
}
inline float clamp(float val, float minVal, float maxVal) {
    return val < minVal ? minVal : (val > maxVal ? maxVal : val);
}
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float easeOutQuad(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }
inline float easeInOutQuad(float t) { return t < 0.5f ? 2.0f * t * t : 1.0f - powf(-2.0f * t + 2.0f, 2.0f) / 2.0f; }
inline float easeOutCubic(float t) { return 1.0f - powf(1.0f - t, 3.0f); }
inline float easeInOutCubic(float t) { return t < 0.5f ? 4.0f * t * t * t : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) / 2.0f; }
inline float easeOutElastic(float t) {
    const float c4 = (2.0f * 3.14159f) / 3.0f;
    return t == 0.0f ? 0.0f : t == 1.0f ? 1.0f : powf(2.0f, -10.0f * t) * sinf((t * 10.0f - 0.75f) * c4) + 1.0f;
}
inline float easeOutBounce(float t) {
    const float n1 = 7.5625f;
    const float d1 = 2.75f;
    if (t < 1.0f / d1) return n1 * t * t;
    else if (t < 2.0f / d1) return n1 * (t -= 1.5f / d1) * t + 0.75f;
    else if (t < 2.5f / d1) return n1 * (t -= 2.25f / d1) * t + 0.9375f;
    else return n1 * (t -= 2.625f / d1) * t + 0.984375f;
}
inline COLORREF adjustBrightness(COLORREF color, float factor) {
    if (factor <= 0) return RGB(0, 0, 0);
    if (factor >= 1) return color;
    int r = static_cast<int>(GetRValue(color) * factor);
    int g = static_cast<int>(GetGValue(color) * factor);
    int b = static_cast<int>(GetBValue(color) * factor);
    return RGB(qMin(r, 255), qMin(g, 255), qMin(b, 255));
}

// ============================================================================
// EasyX Wrapper Functions for QPainter
// ============================================================================
class EasyXWrapper {
public:
    QPainter* painter;
    QPen pen;
    QBrush brush;
    QFont font;
    Qt::Alignment textAlign;

    EasyXWrapper(QPainter* p) : painter(p), textAlign(Qt::AlignLeft) {}

    void setcolor(COLORREF cr) {
        pen.setColor(QColor::fromRgb(cr));
        painter->setPen(pen);
    }
    void setfillcolor(COLORREF cr) {
        brush.setColor(QColor::fromRgb(cr));
        brush.setStyle(Qt::SolidPattern);
        painter->setBrush(brush);
    }
    void setlinecolor(COLORREF cr) {
        pen.setColor(QColor::fromRgb(cr));
        painter->setPen(pen);
    }
    void setbkcolor(COLORREF cr) {
        painter->setBackground(QColor::fromRgb(cr));
    }
    void setbkmode(int mode) {
        painter->setBackgroundMode(mode == OPAQUE ? Qt::OpaqueMode : Qt::TransparentMode);
    }
    void setlinestyle(int style, int width = 1) {
        Qt::PenStyle s = Qt::SolidLine;
        if (style == PS_DASH) s = Qt::DashLine;
        else if (style == PS_DOT) s = Qt::DotLine;
        pen.setStyle(s);
        pen.setWidth(width);
        painter->setPen(pen);
    }
    void settextstyle(int pointSize, int weight, const wchar_t* face) {
        QFont f(QString::fromWCharArray(face), pointSize, weight);
        painter->setFont(f);
    }
    void setfillstyle(int style) { (void)style; }

    void solidrectangle(int x1, int y1, int x2, int y2) {
        painter->fillRect(QRect(x1, y1, x2-x1, y2-y1), brush);
    }
    void rectangle(int x1, int y1, int x2, int y2) {
        painter->drawRect(QRect(x1, y1, x2-x1, y2-y1));
    }
    void line(int x1, int y1, int x2, int y2) {
        painter->drawLine(x1, y1, x2, y2);
    }
    void circle(int x, int y, int radius) {
        painter->drawEllipse(QPoint(x, y), radius, radius);
    }
    void fillellipse(int x, int y, int rx, int ry) {
        painter->setBrush(brush);
        painter->drawEllipse(QPoint(x, y), rx, ry);
    }
    void polygon(const QPoint* pts, int n) {
        QPolygon poly;
        for (int i = 0; i < n; i++) poly.push_back(pts[i]);
        painter->setBrush(brush);
        painter->drawPolygon(poly);
    }
    void polyline(const QPoint* pts, int n) {
        painter->drawPolyline(pts, n);
    }
    void outtextxy(int x, int y, const wchar_t* text) {
        painter->setPen(pen);
        // Use QRect version for alignment control
        painter->drawText(QRect(x, y, 100, 30), Qt::AlignLeft | Qt::AlignTop, QString::fromWCharArray(text));
    }
    int textwidth(const wchar_t* text) {
        return painter->fontMetrics().horizontalAdvance(QString::fromWCharArray(text));
    }
    int textheight(const wchar_t* text) {
        (void)text;
        return painter->fontMetrics().height();
    }
    void cleardevice() {
        // In Qt, this is handled by the widget clearing in paintEvent
    }
};