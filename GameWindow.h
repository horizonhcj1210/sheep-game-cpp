#pragma once
#include <QMainWindow>
#include <QTimer>
#include <QElapsedTimer>
#include "../header/Game.h"

class GameWindow : public QMainWindow {
    Q_OBJECT
public:
    GameWindow();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private slots:
    void gameLoop();

private:
    Game game_;
    QTimer* timer_;
    QElapsedTimer elapsedTimer_;
    int mouseX_;
    int mouseY_;
};