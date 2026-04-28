/**
 * @file main.cpp
 * @brief Program entry point
 */

#include "header/Game.h"
#include <conio.h>
#include <time.h>

#pragma warning(disable: 28159)

int main() {
    initgraph(WINDOW_WIDTH, WINDOW_HEIGHT, SHOWCONSOLE);

    srand(static_cast<unsigned>(time(nullptr)));

    Game game;
    game.init();

    setbkmode(OPAQUE);

    MOUSEMSG msg;
    msg.x = 0;
    msg.y = 0;
    msg.uMsg = 0;

    int frameStartTime = GetTickCount();
    int deltaTime = 0;

    while (true) {
        frameStartTime = GetTickCount();

        while (MouseHit()) {
            msg = GetMouseMsg();
            if (msg.uMsg == WM_LBUTTONDOWN) {
                game.onMouseClick(msg.x, msg.y);
            }
        }

        game.update(deltaTime);

        BeginBatchDraw();
        cleardevice();
        game.draw();
        EndBatchDraw();

        int elapsed = GetTickCount() - frameStartTime;
        if (elapsed < FRAME_TIME) {
            Sleep(FRAME_TIME - elapsed);
        }
        deltaTime = GetTickCount() - frameStartTime;

        if (_kbhit()) {
            int ch = _getch();
            if (ch == 27) {
                break;
            }
        }
    }

    closegraph();
    return 0;
}