// SPDX-License-Identifier: GPL-3.0-or-later

#include "game.hpp"
#include "candidates.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace sudoku8020;

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        ++passed;
        std::cout << "PASS: " << name << '\n';
    } else {
        ++failed;
        std::cerr << "FAIL: " << name << '\n';
    }
}

} // namespace

int main() {
    const std::string puzzle =
        "530070000"
        "600195000"
        "098000060"
        "800060003"
        "400803001"
        "700020006"
        "060000280"
        "000419005"
        "000080079";

    const std::string solution =
        "534678912"
        "672195348"
        "198342567"
        "859761423"
        "426853791"
        "713924856"
        "961537284"
        "287419635"
        "345286179";

    Game game;

    check(!game.active(),
          "Initial session has no puzzle");

    check(game.status() == GameStatus::NoPuzzle,
          "Initial session status");

    check(game.enterDigit(5)
              == ActionResult::NoPuzzle,
          "Reject entry without active puzzle");

    check(game.clearSelected()
              == ActionResult::NoPuzzle,
          "Reject clear without active puzzle");

    check(game.hint() == ActionResult::NoPuzzle,
          "Reject hint without active puzzle");

    check(!game.move(Direction::Right),
          "Reject navigation without puzzle");

    check(!game.select(10),
          "Reject selection without puzzle");

    check(!game.undo() && !game.redo(),
          "Inactive history is harmless");

    check(!game.reset(),
          "Inactive reset is harmless");

    check(!game.selectedValueCorrect(),
          "Inactive correctness check");

    check(game.load(puzzle) == SolveStatus::Unique,
          "Load uniquely solvable puzzle");

    check(game.active(),
          "Loaded session is active");

    check(game.status() == GameStatus::Playing,
          "Loaded session is playing");

    check(game.selected() == 2,
          "Select first editable cell");

    check(game.mode() == InputMode::Number,
          "Default number-entry mode");

    check(!game.autoRemoveNotes(),
          "Automatic note removal initially disabled");

    check(!game.canUndo() && !game.canRedo(),
          "New puzzle has empty history");

    check(game.move(Direction::Right)
              && game.selected() == 3,
          "Navigate right");

    check(game.move(Direction::Down)
              && game.selected() == 12,
          "Navigate down");

    check(game.move(Direction::Left)
              && game.selected() == 11,
          "Navigate left");

    check(game.move(Direction::Up)
              && game.selected() == 2,
          "Navigate up");

    game.select(0);

    check(!game.move(Direction::Up),
          "Stop at top edge");

    check(!game.move(Direction::Left),
          "Stop at left edge");

    game.select(80);

    check(!game.move(Direction::Down),
          "Stop at bottom edge");

    check(!game.move(Direction::Right),
          "Stop at right edge");

    check(!game.select(81),
          "Reject invalid selection");

    check(game.selected() == 80,
          "Invalid selection preserves position");

    bool navigationCorrect = true;

    for (std::size_t i = 0; i < CellCount; ++i) {
        game.select(i);

        const bool moved =
            game.move(Direction::Right);

        navigationCorrect &=
            moved == (i % 9 < 8);

        navigationCorrect &=
            game.selected() ==
                (i % 9 < 8 ? i + 1 : i);

        game.select(i);

        const bool down =
            game.move(Direction::Down);

        navigationCorrect &=
            down == (i / 9 < 8);

        navigationCorrect &=
            game.selected() ==
                (i / 9 < 8 ? i + 9 : i);
    }

    check(navigationCorrect,
          "All 81 right/down navigation positions");

    check(game.undoCount() == 0,
          "Navigation creates no board history");

    game.select(0);

    check(game.enterDigit(9)
              == ActionResult::Rejected,
          "Fixed clue protected");

    check(game.selectedValueCorrect(),
          "Original clue is correct");

    game.select(2);

    check(!game.selectedValueCorrect(),
          "Blank cell not marked correct");

    check(game.enterDigit(10)
              == ActionResult::Rejected,
          "Reject oversized digit");

    check(game.enterDigit(-1)
              == ActionResult::Rejected,
          "Reject negative digit");

    check(game.enterDigit(4)
              == ActionResult::Applied,
          "Enter number");

    check(game.board().cell(2).value == 4,
          "Number stored");

    check(game.selectedValueCorrect(),
          "Correct player value recognized");

    check(game.enterDigit(4)
              == ActionResult::Unchanged,
          "Repeated entry is unchanged");

    check(game.enterDigit(1)
              == ActionResult::Applied,
          "Allow incorrect player value");

    check(!game.selectedValueCorrect(),
          "Incorrect value recognized");

    check(game.status() == GameStatus::Playing,
          "Incorrect entry does not complete game");

    check(game.enterDigit(0)
              == ActionResult::Applied,
          "Zero clears selected value");

    check(game.board().cell(2).value == 0,
          "Selected value cleared");

    game.toggleMode();

    check(game.mode() == InputMode::Pencil,
          "Toggle pencil mode");

    check(game.enterDigit(4)
              == ActionResult::Applied,
          "Enter pencil mark");

    check(containsDigit(
              game.board().cell(2).notes, 4),
          "Pencil mark stored");

    check(game.board().cell(2).value == 0,
          "Pencil mark does not fill cell");

    check(game.enterDigit(4)
              == ActionResult::Applied,
          "Toggle pencil mark off");

    check(game.board().cell(2).notes == 0,
          "Pencil mark removed");

    game.enterDigit(4);

    check(game.enterDigit(0)
              == ActionResult::Applied,
          "Zero clears pencil marks");

    check(game.board().cell(2).notes == 0,
          "All selected marks cleared");

    game.toggleMode();

    check(game.mode() == InputMode::Number,
          "Return to number mode");

    check(game.hint() == ActionResult::Applied,
          "Hint fills correct selected digit");

    check(game.board().cell(2).value == 4,
          "Hint matches verified solution");

    check(game.hint() == ActionResult::Unchanged,
          "Repeated correct hint is unchanged");

    check(game.undo(),
          "Hint can be undone");

    check(game.board().cell(2).value == 0,
          "Undo removes hint");

    check(game.redo(),
          "Hint can be redone");

    check(game.board().cell(2).value == 4,
          "Redo restores hint");

    game.select(0);

    check(game.hint() == ActionResult::Rejected,
          "Hint cannot overwrite original clue");

    game.load(puzzle);

    game.setAutoRemoveNotes(true);

    game.select(3);
    game.setMode(InputMode::Pencil);
    game.enterDigit(4);
    game.enterDigit(6);

    game.select(2);
    game.setMode(InputMode::Number);

    const auto beforePeerEntry = game.undoCount();

    game.enterDigit(4);

    check(!containsDigit(
              game.board().cell(3).notes, 4),
          "Game preference removes peer mark");

    check(containsDigit(
              game.board().cell(3).notes, 6),
          "Unrelated peer mark retained");

    check(game.undoCount() == beforePeerEntry + 1,
          "Peer changes form one transaction");

    game.undo();

    check(containsDigit(
              game.board().cell(3).notes, 4),
          "Undo restores peer mark");

    check(game.board().cell(2).value == 0,
          "Undo restores selected value");

    game.redo();

    const auto beforeValues =
        game.board().valuesString();

    const auto beforeUndo = game.undoCount();
    const auto beforeSelection = game.selected();

    check(game.load("123") == SolveStatus::Invalid,
          "Reject malformed replacement puzzle");

    check(game.load(std::string(81, '0'))
              == SolveStatus::Multiple,
          "Reject ambiguous replacement puzzle");

    const std::string impossible =
        "012345678"
        "900000000"
        + std::string(63, '0');

    check(game.load(impossible)
              == SolveStatus::Unsolvable,
          "Reject impossible replacement puzzle");

    check(game.board().valuesString() == beforeValues,
          "Rejected loads preserve board");

    check(game.undoCount() == beforeUndo,
          "Rejected loads preserve history");

    check(game.selected() == beforeSelection,
          "Rejected loads preserve selection");

    check(game.autoRemoveNotes(),
          "Rejected loads preserve preferences");

    check(game.load(puzzle) == SolveStatus::Unique,
          "Reload valid puzzle");

    check(game.autoRemoveNotes(),
          "New puzzle preserves gameplay preference");

    check(game.mode() == InputMode::Number,
          "New puzzle restores number mode");

    check(game.undoCount() == 0,
          "New puzzle clears history");

    bool entriesCorrect = true;

    for (std::size_t i = 0; i < CellCount; ++i) {
        if (!game.board().cell(i).fixed()) {
            game.select(i);

            entriesCorrect &=
                game.enterDigit(solution[i] - '0')
                    == ActionResult::Applied;
        }
    }

    check(entriesCorrect,
          "Complete puzzle through game interface");

    check(game.status() == GameStatus::Completed,
          "Detect successful completion");

    check(game.board().valuesString() == solution,
          "Completed board matches solution");

    check(game.undoCount() == 51,
          "Completion records all 51 player entries");

    check(game.enterDigit(1)
              == ActionResult::Completed,
          "Protect completed puzzle from edits");

    check(game.clearSelected()
              == ActionResult::Completed,
          "Protect completed puzzle from clearing");

    check(game.hint() == ActionResult::Completed,
          "Completed puzzle requires no hint");

    check(game.undoCount() == 51,
          "Blocked completion edits consume no history");

    check(game.undo(),
          "Undo remains available after completion");

    check(game.status() == GameStatus::Playing,
          "Undo reopens completed game");

    check(game.redo(),
          "Redo remains available");

    check(game.status() == GameStatus::Completed,
          "Redo restores completion");

    check(game.reset(),
          "Completed game can be reset");

    check(game.status() == GameStatus::Playing,
          "Reset reopens game");

    check(game.board().valuesString() == puzzle,
          "Reset restores original puzzle");

    check(game.undo(),
          "Reset remains reversible");

    check(game.status() == GameStatus::Completed,
          "Undo reset restores completion");

    check(game.load(solution) == SolveStatus::Unique,
          "Accept valid already-completed board");

    check(game.status() == GameStatus::Completed,
          "Recognize completed input immediately");

    check(!game.canUndo() && !game.canRedo(),
          "Completed input has no player history");

    check(!game.reset(),
          "Reset of immutable completed board is no-op");

    std::cout
        << "\n=== GAME SESSION TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n';

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
