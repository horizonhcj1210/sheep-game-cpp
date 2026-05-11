QT       += core gui widgets multimedia
greaterThan(QT_MAJOR_VERSION, 5): QT += widgets
CONFIG += c++17
TARGET = sheep
TEMPLATE = app
SOURCES += \
    main.cpp \
    source/Animator.cpp \
    source/Card.cpp \
    source/CardPool.cpp \
    source/Game.cpp \
    source/LayerManager.cpp \
    source/LevelGenerator.cpp \
    source/SelectSlot.cpp \
    source/TempSlot.cpp \
    ui/GameWindow.cpp \
    ui/GameWidget.cpp
HEADERS += \
    header/Animator.h \
    header/Card.h \
    header/CardPool.h \
    header/Common.h \
    header/Game.h \
    header/LayerManager.h \
    header/LevelGenerator.h \
    header/SelectSlot.h \
    header/TempSlot.h \
    ui/GameWindow.h \
    ui/GameWidget.h
INCLUDEPATH += $$PWD/header $$PWD/source

icons.path = $$OUT_PWD/card_icons
icons.files += card_icons/*.png
INSTALLS += icons

sheep_img.path = $$OUT_PWD
sheep_img.files += sheep.png
INSTALLS += sheep_img

DISTFILES += \
    .qtcreator/sheep.pro.user

# Copy card icons to build directory
icons.path = $$OUT_PWD/card_icons
icons.files += card_icons/*.png
INSTALLS += icons

# Copy sheep image to build directory
sheep_img.path = $$OUT_PWD
sheep_img.files += sheep.png
INSTALLS += sheep_img

DISTFILES += \
    .qtcreator/sheep.pro.user