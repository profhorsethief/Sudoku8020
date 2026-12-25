// SPDX-License-Identifier: GPL-3.0-or-later
#include "gamecontroller.hpp"
#include "completion_codec.hpp"

#include <QCoreApplication>
#include <QJsonArray>
#include <QVariantMap>
#include <cstdlib>
#include <iostream>

using namespace sudoku8020;
static int passed = 0, failed = 0;
static void check(bool condition, const char* name)
{
    std::cout << (condition ? "PASS: " : "FAIL: ") << name << '\n';
    condition ? ++passed : ++failed;
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    GameController game;
    game.setSessionPaused(true);
    if (!game.initializeCatalog() || !game.newGame("easy"))
        return EXIT_FAILURE;

    const auto id = game.puzzleId();
    check(game.completionRecords().isEmpty(), "Catalog game initially unrecorded");

    for (const auto& value : game.cells()) {
        const auto cell = value.toMap();
        if (cell.value("fixed").toBool())
            continue;
        const int index = cell.value("index").toInt();
        if ((game.selected() != index && !game.selectCell(index)) || !game.hint())
            return EXIT_FAILURE;
    }
    check(game.completed(), "Complete actual catalog puzzle with hints");
    check(game.completionRecords().size() == 1, "Completion creates one record");
    const auto rows = game.completionRecords();
    if (rows.size() != 1)
        return EXIT_FAILURE;
    check(rows.at(0).toMap().value("id").toString() == id, "Stable puzzle ID recorded");
    check(rows.at(0).toMap().value("bestHints").toInt() == game.hintsUsed() &&
          rows.at(0).toMap().value("hintFreeSeconds").toInt() == -1, "Final hint count and clean exclusion");
    const auto encoded = game.exportCompletionRecords();
    check(game.undo() && !game.completed(), "Undo reopens game");
    check(game.exportCompletionRecords() == encoded, "Undo retains permanent completion record");
    check(game.redo() && game.completed(), "Redo completes game");
    check(game.exportCompletionRecords() == encoded, "Redo does not duplicate record");
    check(game.decodeCompletionRecords(encoded).has_value(), "Decode catalog ledger");
    const auto decoded = game.decodeCompletionRecords(encoded);
    if (!decoded)
        return EXIT_FAILURE;
    check(CompletionCodec::encode(*decoded) == encoded, "Exact JSON round trip");
    auto malformed = encoded;
    malformed.insert("schema", 2);
    check(!game.decodeCompletionRecords(malformed), "Reject future ledger schema");
    auto array = encoded.value("records").toArray();
    if (array.size() != 1)
        return EXIT_FAILURE;
    auto row = array.at(0).toObject();
    array.append(row);
    malformed = encoded;
    malformed.insert("records", array);
    check(!game.decodeCompletionRecords(malformed), "Reject duplicate ID");
    auto reject = [&](const char* name, const QJsonObject& badRow) {
        QJsonArray bad;
        bad.append(badRow);
        auto object = encoded;
        object.insert("records", bad);
        check(!game.decodeCompletionRecords(object), name);
    };
    auto altered = row;
    altered.insert("id", "not-in-catalog");
    reject("Reject unknown puzzle", altered);
    altered = row;
    altered.insert("difficulty", 1);
    reject("Reject incorrect difficulty", altered);
    altered = row;
    altered.insert("bestMilliseconds", 0.25);
    reject("Reject fractional time", altered);
    altered = row;
    altered.insert("bestHints", 0);
    reject("Reject missing hint-free record", altered);
    altered = row;
    altered.remove("hintFreeMilliseconds");
    reject("Reject absent hint-free field", altered);

    GameController restored;
    restored.setSessionPaused(true);
    if (!restored.initializeCatalog() ||
        !restored.restoreSelection(game.exportSelection()) ||
        !restored.restoreSession(game.exportSession()))
        return EXIT_FAILURE;
    check(restored.completionRecords().isEmpty(), "Session restoration alone adds no record");
    restored.installCompletionRecords(*decoded);
    check(restored.exportCompletionRecords() == encoded, "Restore completed bundle idempotently");
    restored.installCompletionRecords(CompletionRecords{});
    check(restored.exportCompletionRecords() == encoded, "Import one provable legacy completion");
    check(restored.newGame("medium") &&
          restored.exportCompletionRecords() == encoded, "New game preserves history");
    if (!restored.loadPuzzle("034678912672195348198342567859761423426853791713924856961537284287419635345286179"))
        return EXIT_FAILURE;
    check(restored.enterDigit(5) && restored.completed(), "Complete custom puzzle");
    check(restored.exportCompletionRecords() == encoded, "Custom puzzle excluded");
    std::cout << "Passed: " << passed << "\nFailed: " << failed << '\n';
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
