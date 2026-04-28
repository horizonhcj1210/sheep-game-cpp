#pragma once
#pragma warning(disable: 28159)
#include <graphics.h>

constexpr int WINDOW_WIDTH = 1200;
constexpr int WINDOW_HEIGHT = 800;
constexpr int TARGET_FPS = 60;
constexpr int FRAME_TIME = 1000 / TARGET_FPS;

constexpr int CARD_WIDTH = 80;
constexpr int CARD_HEIGHT = 80;

constexpr int LAYER_COUNT = 9;
constexpr int MAX_STACK = 7;
constexpr int PATTERN_COUNT = 16;
constexpr int PATTERN_PER_LEVEL_MIN = 12;
constexpr int PATTERN_PER_LEVEL_MAX = 12;
constexpr int MATCH_COUNT = 3;

constexpr int LAYER_CARD_COUNTS[LAYER_COUNT] = {
    64, 56, 42, 32, 20, 12, 6, 20, 20
};
constexpr int PLAY_AREA_CARD_COUNT = 272;
constexpr int TOTAL_CARD_COUNT = 272;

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
enum GameState { GAME_PLAYING = 0, GAME_WIN, GAME_LOSE };

enum ItemType {
    ITEM_UNDO = 0, ITEM_SHUFFLE, ITEM_CLEAR, ITEM_COUNT
};

constexpr int ITEM_UNDO_COUNT = 3;
constexpr int ITEM_SHUFFLE_COUNT = 3;
constexpr int ITEM_CLEAR_COUNT = 1;

constexpr float BRIGHTNESS_COVERED = 0.45f;
constexpr COLORREF SELECTED_BORDER_COLOR = RGB(255, 0, 0);
constexpr int SELECTED_BORDER_WIDTH = 3;
constexpr COLORREF WARNING_COLOR = RGB(255, 0, 0);

constexpr float HOVER_FLOAT_OFFSET = 5.0f;
constexpr float HOVER_SCALE = 1.05f;
constexpr float SELECTED_FLOAT_OFFSET = 8.0f;
constexpr float SELECTED_SCALE = 1.1f;

constexpr int ANIM_ELIMINATE_GATHER = 100;
constexpr int ANIM_ELIMINATE_ZOOM = 100;
constexpr int ANIM_ELIMINATE_SPIN = 300;
constexpr int ANIM_ELIMINATE_FADE = 100;
constexpr int ANIM_ELIMINATE_TOTAL = 600;

constexpr int ANIM_MOVE_DURATION = 200;
constexpr int ANIM_FLIP_DURATION = 100;
constexpr int ANIM_SHUFFLE_DURATION = 500;
constexpr int ANIM_SELECT_DURATION = 50;
constexpr int ANIM_WARNING_INTERVAL = 200;
constexpr int ANIM_SHAKE_DURATION = 50;

constexpr int CARD_RANDOM_OFFSET_MIN = 0;
constexpr int CARD_RANDOM_OFFSET_MAX = 0;
constexpr int LAYER_OFFSET_DELTA = 15;

constexpr int FROZEN_CARDS_PER_LAYER = 8;
constexpr int FROZEN_LAYER_COUNT = 6;
constexpr int ICE_SHATTER_DURATION = 400;
constexpr int ICE_PARTICLE_COUNT = 30;
constexpr COLORREF ICE_COLOR = RGB(150, 200, 255);
constexpr COLORREF ICE_EDGE_COLOR = RGB(100, 150, 255);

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

inline int randomInt(int minVal, int maxVal) {
    return minVal + rand() % (maxVal - minVal + 1);
}
inline float clamp(float val, float minVal, float maxVal) {
    return val < minVal ? minVal : (val > maxVal ? maxVal : val);
}
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline COLORREF adjustBrightness(COLORREF color, float factor) {
    if (factor <= 0) return RGB(0, 0, 0);
    if (factor >= 1) return color;
    int r = static_cast<int>(GetRValue(color) * factor);
    int g = static_cast<int>(GetGValue(color) * factor);
    int b = static_cast<int>(GetBValue(color) * factor);
    return RGB(min(r, 255), min(g, 255), min(b, 255));
}
inline bool isFlashing(int intervalMs = ANIM_WARNING_INTERVAL) {
    DWORD t = GetTickCount();
    return (t % (static_cast<DWORD>(intervalMs) * 2)) < static_cast<DWORD>(intervalMs);
}
inline DWORD getCurrentTick() { return GetTickCount(); }