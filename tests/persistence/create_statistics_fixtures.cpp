// SPDX-License-Identifier: GPL-3.0-or-later
// Device acceptance fixtures only. Never writes the normal game save.
#include "gamecontroller.hpp"
#include "catalog_loader.hpp"
#include "preference_codec.hpp"
#include "save_store.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QVariantMap>
#include <array>
#include <cstdlib>
#include <iostream>

using namespace sudoku8020;

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    if (argc == 4 && app.arguments().at(1) == "--inspect") {
        bool numberOk = false;
        const int expected = app.arguments().at(3).toInt(&numberOk);
        if (!numberOk || (expected != 1 && expected != 11))
            return EXIT_FAILURE;
        const auto saved = SaveStore::read(app.arguments().at(2));
        if (!saved.loaded())
            return EXIT_FAILURE;
        GameController check;
        check.setSessionPaused(true);
        if (!check.initializeCatalog() ||
            !check.restoreSelection(saved.payload.value("selection").toObject()) ||
            !check.restoreSession(saved.payload.value("session").toObject()))
            return EXIT_FAILURE;
        const auto decoded = check.decodeCompletionRecords(
            saved.payload.value("completionRecords").toObject());
        if (!decoded || decoded->entries().size() != static_cast<std::size_t>(expected))
            return EXIT_FAILURE;
        if (expected == 1) {
            const auto pos = decoded->entries().find(check.puzzleId().toStdString());
            if (!check.completed() || pos == decoded->entries().end() ||
                pos->second.bestHints != check.hintsUsed() ||
                pos->second.hintFreeMilliseconds)
                return EXIT_FAILURE;
        } else {
            std::array<int, 4> levels{{0, 0, 0, 0}};
            for (const auto& entry : decoded->entries())
                ++levels[static_cast<std::size_t>(entry.second.difficulty)];
            if (levels != std::array<int, 4>{{8, 1, 1, 1}})
                return EXIT_FAILURE;
        }
        std::cout << "SAVE INTEGRITY AND RECORD COUNT: PASS "
                  << expected << '\n';
        return EXIT_SUCCESS;
    }
    if (argc != 2)
        return EXIT_FAILURE;
    const QString dir = app.arguments().at(1);
    if (!QFileInfo(dir).isAbsolute() || !QDir().mkpath(dir))
        return EXIT_FAILURE;
    const QString legacy = dir + "/legacy.json";
    const QString browse = dir + "/browse.json";
    if (QFileInfo::exists(legacy) || QFileInfo::exists(browse))
        return EXIT_FAILURE;

    GameController game;
    game.setSessionPaused(true);
    if (!game.initializeCatalog() || !game.newGame("easy"))
        return EXIT_FAILURE;

    for (const auto& value : game.cells()) {
        const auto cell = value.toMap();
        if (cell.value("fixed").toBool())
            continue;
        const int index = cell.value("index").toInt();
        if ((game.selected() != index && !game.selectCell(index)) || !game.hint())
            return EXIT_FAILURE;
    }
    if (!game.completed() || !game.undo() || game.completed() || !game.canRedo())
        return EXIT_FAILURE;

    PreferenceSnapshot preferences;
    preferences.backgroundFile = QStringLiteral("new-forest-01.jpg");

    QJsonObject bundle;
    bundle.insert("schema", 1);
    bundle.insert("session", game.exportSession());
    bundle.insert("selection", game.exportSelection());
    bundle.insert("preferences", PreferenceCodec::encode(preferences));
    QString error;
    // Exactly the older bundle shape, with one real catalog move awaiting redo.
    if (!SaveStore::write(legacy, bundle, &error)) {
        std::cerr << error.toStdString() << '\n';
        return EXIT_FAILURE;
    }
    std::cout << "LEGACY FIXTURE READY " << game.puzzleId().toStdString() << '\n';

    // Separate synthetic history for paging/appearance checks only.
    const auto catalog = loadPuzzleCatalog(QStringLiteral(":/puzzles/catalog.json"));
    CompletionRecords seeded;
    std::array<int, 4> counts{{0, 0, 0, 0}};
    for (const auto& puzzle : catalog) {
        const auto level = static_cast<std::size_t>(puzzle.difficulty);
        if (level >= counts.size() ||
            counts[level] >= (level == 0 ? 8 : 1) ||
            puzzle.id == game.puzzleId().toStdString())
            continue;
        const auto ms = 120000 + counts[level] * 13000;
        if (!seeded.remember(puzzle.id, puzzle.difficulty, ms, counts[level] % 3))
            return EXIT_FAILURE;
        ++counts[level];
    }
    if (seeded.entries().size() != 11)
        return EXIT_FAILURE;
    game.installCompletionRecords(seeded);
    bundle.insert("completionRecords", game.exportCompletionRecords());
    if (!SaveStore::write(browse, bundle, &error)) {
        std::cerr << error.toStdString() << '\n';
        return EXIT_FAILURE;
    }
    std::cout << "BROWSE FIXTURE READY 11 records (8 easy; 1 each other level)\n";
    return EXIT_SUCCESS;
}
