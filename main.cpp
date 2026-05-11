#include <QApplication>
#include "ui/GameWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // Seed random number generator
    srand(static_cast<unsigned>(time(nullptr)));

    GameWindow window;
    window.setWindowTitle("Sheep Sheep");
    window.setFixedSize(1200, 800);
    window.show();

    return app.exec();
}