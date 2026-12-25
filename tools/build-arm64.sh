#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TARGET="SailfishOS-5.1.0.11-aarch64"
BUILD="$ROOT/build-host/arm64-gui"

. /etc/os-release

if [ "$ID" != sailfishos ]; then
    echo "Run this script inside the Sailfish SDK."
    exit 1
fi

mkdir -p "$BUILD"
cd "$BUILD"

mb2 -t "$TARGET" build-init

mb2 -t "$TARGET" build-shell sh -c '
    set -eu

    moc ../../src/controller/gamecontroller.hpp \
        -o moc_gamecontroller.cpp

    rcc -name sudoku8020 \
        ../../qml/resources.qrc \
        -o qrc_sudoku8020.cpp

    QT_FLAGS="$(
        pkg-config --cflags \
            Qt5Core Qt5Gui Qt5Qml Qt5Quick |
            sed "s/-I/-isystem /g"
    )"

    g++ \
        -std=c++17 -O2 -fPIC \
        -Wall -Wextra -Wpedantic -Werror \
        $QT_FLAGS \
        -I../../src/engine \
        -I../../src/controller \
        -I../../src/catalog \
        -I../../src/persistence \
        ../../src/engine/board.cpp \
        ../../src/engine/validation.cpp \
        ../../src/engine/candidates.cpp \
        ../../src/engine/solver.cpp \
        ../../src/engine/history.cpp \
        ../../src/engine/game.cpp \
        ../../src/catalog/puzzle_selector.cpp \
        ../../src/catalog/catalog_loader.cpp \
        ../../src/persistence/save_store.cpp \
        ../../src/persistence/session_codec.cpp \
        ../../src/persistence/selector_codec.cpp \
        ../../src/persistence/preference_codec.cpp \
        ../../src/controller/gamecontroller.cpp \
        ../../src/app/main.cpp \
        moc_gamecontroller.cpp \
        qrc_sudoku8020.cpp \
        -o sudoku8020.new \
        $(pkg-config --libs \
            Qt5Core Qt5Gui Qt5Qml Qt5Quick)
'

file sudoku8020.new | grep -qi aarch64

mv sudoku8020.new sudoku8020

echo "=== ARM64 BUILD COMPLETE ==="

file sudoku8020
ls -lh sudoku8020
sha256sum sudoku8020
