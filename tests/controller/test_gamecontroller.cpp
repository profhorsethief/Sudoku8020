// SPDX-License-Identifier: GPL-3.0-or-later

#include "gamecontroller.hpp"

#include <QCoreApplication>
#include <QVariantMap>
#include <QSet>

#include <cstdlib>
#include <iostream>

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const char* message)
{
    if (condition) {
        ++passed;
        std::cout << "PASS: ";
    } else {
        ++failed;
        std::cout << "FAIL: ";
    }

    std::cout << message << '\n';
}

QVariantMap cell(
    const GameController& controller,
    int index
)
{
    return controller.cells().at(index).toMap();
}

int value(
    const GameController& controller,
    int index
)
{
    return cell(controller, index)
        .value("value").toInt();
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    GameController controller;

    int boardSignals = 0;
    int selectionSignals = 0;
    int modeSignals = 0;
    int preferenceSignals = 0;
    int completionSignals = 0;

    QObject::connect(
        &controller,
        &GameController::boardChanged,
        [&]() { ++boardSignals; }
    );

    QObject::connect(
        &controller,
        &GameController::selectionChanged,
        [&]() { ++selectionSignals; }
    );

    QObject::connect(
        &controller,
        &GameController::modeChanged,
        [&]() { ++modeSignals; }
    );

    QObject::connect(
        &controller,
        &GameController::preferencesChanged,
        [&]() { ++preferenceSignals; }
    );

    QObject::connect(
        &controller,
        &GameController::puzzleCompleted,
        [&]() { ++completionSignals; }
    );

    check(
        controller.loadDemo(),
        "Load demo puzzle"
    );

    check(
        controller.cells().size() == 81,
        "Expose all 81 cells"
    );

    check(
        controller.selected() == 2,
        "Select first editable cell"
    );

    check(
        boardSignals == 1,
        "Load emits board signal"
    );

    check(
        selectionSignals == 1,
        "Load emits selection signal"
    );

    check(
        modeSignals == 1,
        "Load emits mode signal"
    );

    check(
        value(controller, 0) == 5,
        "Expose original clue"
    );

    check(
        cell(controller, 0)
            .value("fixed").toBool(),
        "Expose fixed-cell state"
    );

    check(
        !cell(controller, 2)
            .value("fixed").toBool(),
        "Expose editable-cell state"
    );

    check(
        controller.moveRight(),
        "Navigate right"
    );

    check(
        controller.selected() == 3,
        "Expose updated selection"
    );

    check(
        controller.moveLeft(),
        "Navigate left"
    );

    check(
        controller.moveDown(),
        "Navigate down"
    );

    check(
        controller.moveUp(),
        "Navigate up"
    );

    check(
        !controller.selectCell(-1),
        "Reject negative cell index"
    );

    check(
        !controller.selectCell(81),
        "Reject oversized cell index"
    );

    controller.selectCell(0);

    check(
        !controller.enterDigit(9),
        "Protect original clue"
    );

    check(
        value(controller, 0) == 5,
        "Original clue remains unchanged"
    );

    controller.selectCell(2);

    check(
        controller.enterDigit(4),
        "Enter correct digit"
    );

    check(
        value(controller, 2) == 4,
        "Expose entered digit"
    );

    check(
        controller.canUndo(),
        "Expose undo availability"
    );

    check(
        controller.undo(),
        "Undo entered digit"
    );

    check(
        value(controller, 2) == 0,
        "Undo restores empty cell"
    );

    check(
        controller.canRedo(),
        "Expose redo availability"
    );

    check(
        controller.redo(),
        "Redo entered digit"
    );

    check(
        value(controller, 2) == 4,
        "Redo restores digit"
    );

    check(
        controller.enterDigit(5),
        "Allow conflicting digit"
    );

    check(
        cell(controller, 2)
            .value("conflict").toBool(),
        "Expose player conflict"
    );

    check(
        cell(controller, 0)
            .value("conflict").toBool(),
        "Expose conflicting original clue"
    );

    check(
        controller.clearCell(),
        "Clear conflicting digit"
    );

    controller.toggleMode();

    check(
        controller.pencilMode(),
        "Expose pencil mode"
    );

    check(
        controller.enterDigit(4),
        "Enter pencil mark"
    );

    check(
        cell(controller, 2)
            .value("notes")
            .toList()
            .contains(QVariant(4)),
        "Expose pencil-mark list"
    );

    check(
        value(controller, 2) == 0,
        "Pencil mark leaves cell empty"
    );

    check(
        controller.hint(),
        "Apply hint in pencil mode"
    );

    check(
        value(controller, 2) == 4,
        "Hint exposes correct value"
    );

    check(
        controller.undo(),
        "Undo hint"
    );

    check(
        cell(controller, 2)
            .value("notes")
            .toList()
            .contains(QVariant(4)),
        "Undo restores pencil mark"
    );

    controller.setAutoRemoveNotes(true);

    check(
        controller.autoRemoveNotes(),
        "Expose automatic-note preference"
    );

    check(
        preferenceSignals == 1,
        "Preference emits signal"
    );

    controller.setAutoRemoveNotes(true);

    check(
        preferenceSignals == 1,
        "Unchanged preference emits no signal"
    );

    check(
        !controller.loadPuzzle("invalid"),
        "Reject malformed puzzle"
    );

    check(
        controller.selected() == 2,
        "Rejected puzzle preserves selection"
    );

    check(
        controller.loadDemo(),
        "Reload demo puzzle"
    );

    check(
        !controller.pencilMode(),
        "Reload restores number mode"
    );

    check(
        controller.autoRemoveNotes(),
        "Reload preserves preference"
    );

    check(
        !controller.canUndo(),
        "Reload clears undo history"
    );

    const QString solution = QStringLiteral(
        "534678912"
        "672195348"
        "198342567"
        "859761423"
        "426853791"
        "713924856"
        "961537284"
        "287419635"
        "345286179"
    );

    bool allEntries = true;

    for (int i = 0; i < 81; ++i) {

        if (cell(controller, i)
                .value("fixed").toBool()) {
            continue;
        }

        controller.selectCell(i);

        if (!controller.enterDigit(
                solution.at(i).digitValue())) {
            allEntries = false;
        }
    }

    check(
        allEntries,
        "Complete puzzle through Qt controller"
    );

    check(
        controller.completed(),
        "Expose completion state"
    );

    check(
        completionSignals == 1,
        "Emit completion signal exactly once"
    );

    check(
        !controller.clearCell(),
        "Protect completed puzzle"
    );

    check(
        controller.undo(),
        "Undo completed puzzle"
    );

    check(
        !controller.completed(),
        "Undo reopens game"
    );

    check(
        controller.redo(),
        "Redo completed puzzle"
    );

    check(
        completionSignals == 2,
        "Redo emits completion signal"
    );

    check(
        controller.reset(),
        "Reset completed puzzle"
    );

    check(
        !controller.completed(),
        "Reset reopens game"
    );

    check(
        value(controller, 2) == 0,
        "Reset restores original puzzle"
    );


    // Phase 5 catalog integration regression.

    GameController library;

    int catalogSignals = 0;
    int identitySignals = 0;

    bool identityAvailableOnBoard = true;

    QObject::connect(
        &library,
        &GameController::catalogChanged,
        [&]() { ++catalogSignals; }
    );

    QObject::connect(
        &library,
        &GameController::puzzleIdentityChanged,
        [&]() { ++identitySignals; }
    );

    QObject::connect(
        &library,
        &GameController::boardChanged,
        [&]() {
            if (library.puzzleId().isEmpty() ||
                library.difficulty().isEmpty()) {

                identityAvailableOnBoard = false;
            }
        }
    );

    check(
        !library.catalogReady(),
        "Catalog initially unloaded"
    );

    check(
        library.initializeCatalog(),
        "Initialize embedded catalog"
    );

    check(
        library.catalogReady(),
        "Expose catalog readiness"
    );

    check(
        catalogSignals == 1,
        "Catalog initialization emits signal"
    );

    check(
        library.puzzleCount("easy") == 80 &&
        library.puzzleCount("medium") == 80 &&
        library.puzzleCount("hard") == 80 &&
        library.puzzleCount("expert") == 50,
        "Expose all difficulty inventories"
    );

    check(
        library.puzzleCount("invalid") == 0,
        "Reject invalid difficulty count"
    );

    check(
        library.newGame("Easy"),
        "Start Easy puzzle"
    );

    const QString firstId = library.puzzleId();

    check(
        !firstId.isEmpty(),
        "Expose stable puzzle identifier"
    );

    check(
        library.difficulty() == "easy",
        "Expose normalized difficulty"
    );

    check(
        identitySignals == 1,
        "New game emits identity signal"
    );

    check(
        library.remainingPuzzles("easy") == 79,
        "Consume one Easy puzzle"
    );

    check(
        library.remainingPuzzles("medium") == 80,
        "Preserve Medium queue"
    );

    const auto originalCells = library.cells();

    check(
        library.hint(),
        "Apply hint to catalog puzzle"
    );

    check(
        library.canUndo(),
        "Catalog puzzle supports undo"
    );

    check(
        library.reset(),
        "Reset catalog puzzle"
    );

    check(
        library.cells() == originalCells,
        "Reset restores original clues"
    );

    check(
        library.puzzleId() == firstId,
        "Reset preserves puzzle identity"
    );

    check(
        library.remainingPuzzles("easy") == 79,
        "Reset does not consume another puzzle"
    );

    check(
        !library.newGame("invalid"),
        "Reject invalid new-game difficulty"
    );

    check(
        library.puzzleId() == firstId &&
        library.cells() == originalCells,
        "Rejected request preserves current puzzle"
    );

    check(
        library.initializeCatalog(),
        "Repeated catalog initialization succeeds"
    );

    check(
        library.remainingPuzzles("easy") == 79,
        "Repeated initialization preserves queue"
    );

    library.setAutoRemoveNotes(true);

    check(
        library.newGame("medium"),
        "Start Medium puzzle"
    );

    check(
        library.difficulty() == "medium" &&
        library.puzzleId() != firstId,
        "Difficulty change updates identity"
    );

    check(
        library.autoRemoveNotes(),
        "New game preserves gameplay preference"
    );

    check(
        !library.canUndo() &&
        !library.canRedo() &&
        !library.pencilMode(),
        "New game clears previous gameplay state"
    );

    check(
        library.remainingPuzzles("easy") == 79 &&
        library.remainingPuzzles("medium") == 79,
        "Independent queues survive difficulty change"
    );

    check(
        library.newGame("hard"),
        "Start Hard puzzle"
    );

    check(
        library.newGame("expert"),
        "Start Expert puzzle"
    );

    QSet<QString> seen;
    seen.insert(firstId);

    bool fullCycle = true;

    for (int i = 0; i < 79; ++i) {
        if (!library.newGame("easy") ||
            seen.contains(library.puzzleId())) {

            fullCycle = false;
            break;
        }

        seen.insert(library.puzzleId());
    }

    check(
        fullCycle && seen.size() == 80,
        "Controller completes nonrepeating Easy cycle"
    );

    check(
        library.remainingPuzzles("easy") == 0,
        "Controller reports exhausted queue"
    );

    const QString lastId = library.puzzleId();

    check(
        library.newGame("easy") &&
        library.puzzleId() != lastId,
        "Controller prevents cross-cycle repetition"
    );

    check(
        library.remainingPuzzles("easy") == 79,
        "Controller refills exhausted queue"
    );

    check(
        library.loadDemo(),
        "Practice puzzle remains available"
    );

    check(
        library.puzzleId() == "practice-demo" &&
        library.difficulty() == "practice",
        "Practice puzzle has separate identity"
    );

    check(
        !library.loadPuzzle("invalid"),
        "Reject invalid custom puzzle"
    );

    check(
        library.puzzleId() == "practice-demo",
        "Invalid custom puzzle preserves identity"
    );

    check(
        identityAvailableOnBoard,
        "Puzzle identity available before board signals"
    );

    std::cout
        << "\n=== QT CONTROLLER TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n'
        << "Board signals: " << boardSignals << '\n'
        << "Selection signals: "
        << selectionSignals << '\n'
        << "Mode signals: " << modeSignals << '\n'
        << "Completion signals: "
        << completionSignals << '\n';

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
