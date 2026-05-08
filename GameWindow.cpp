#include "GameWindow.h"
#include <QMouseEvent>
#include <QPainter>

GameWindow::GameWindow()
    : mouseX_(0), mouseY_(0) {
    QWidget* central = new QWidget(this);
    setCentralWidget(central);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &GameWindow::gameLoop);
    timer_->start(16); // ~60 FPS

    elapsedTimer_.start();
}

void GameWindow::gameLoop() {
    int deltaTime = static_cast<int>(elapsedTimer_.elapsed());
    elapsedTimer_.restart();

    game_.update(deltaTime);
    update();
}

void GameWindow::mousePressEvent(QMouseEvent* event) {
    game_.onMouseClick(
        static_cast<int>(event->position().x()),
        static_cast<int>(event->position().y())
    );
}

void GameWindow::mouseMoveEvent(QMouseEvent* event) {
    mouseX_ = static_cast<int>(event->position().x());
    mouseY_ = static_cast<int>(event->position().y());
}

void GameWindow::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    game_.draw(painter);
}