// SPDX-License-Identifier: GPL-3.0-or-later

#include "game.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace sudoku8020;

namespace {

const std::string Puzzle =
    "530070000"
    "600195000"
    "098000060"
    "800060003"
    "400803001"
    "700020006"
    "060000280"
    "000419005"
    "000080079";

const std::string OneCell =
    "034678912"
    "672195348"
    "198342567"
    "859761423"
    "426853791"
    "713924856"
    "961537284"
    "287419635"
    "345286179";

int passed = 0;
int failed = 0;

void check(bool condition, const char* label)
{
    if (condition) {
        ++passed;
        std::cout << "PASS: " << label << '\n';
    } else {
        ++failed;
        std::cout << "FAIL: " << label << '\n';
    }
}

bool sameBoard(
    const Board& a,
    const Board& b
)
{
    for (std::size_t i = 0; i < CellCount; ++i) {
        const auto& x = a.cell(i);
        const auto& y = b.cell(i);

        if (x.clue != y.clue ||
            x.value != y.value ||
            x.notes != y.notes)
            return false;
    }

    return true;
}

bool sameBoardSnapshot(
    const BoardSnapshot& a,
    const BoardSnapshot& b
)
{
    return a.values == b.values &&
        a.notes == b.notes;
}

bool sameState(
    const GameSnapshot& a,
    const GameSnapshot& b
)
{
    const auto& x = a.history;
    const auto& y = b.history;

    if (a.selected != b.selected ||
        a.mode != b.mode ||
        a.autoRemoveNotes != b.autoRemoveNotes ||
        x.clues != y.clues ||
        !sameBoardSnapshot(x.current, y.current) ||
        x.undo.size() != y.undo.size() ||
        x.redo.size() != y.redo.size())
        return false;

    for (std::size_t i = 0; i < x.undo.size(); ++i) {
        if (!sameBoardSnapshot(x.undo[i], y.undo[i]))
            return false;
    }

    for (std::size_t i = 0; i < x.redo.size(); ++i) {
        if (!sameBoardSnapshot(x.redo[i], y.redo[i]))
            return false;
    }

    return true;
}

bool rejectedWithoutChange(
    Game& game,
    const GameSnapshot& invalid
)
{
    const auto before = game.snapshot();

    if (game.restore(invalid))
        return false;

    const auto after = game.snapshot();

    return before && after &&
        sameState(*before, *after);
}

} // namespace

int main()
{
    Game original;

    check(
        !original.snapshot().has_value(),
        "Inactive game has no snapshot"
    );

    check(
        original.load(Puzzle) == SolveStatus::Unique,
        "Load deterministic puzzle"
    );

    original.setAutoRemoveNotes(true);
    original.setMode(InputMode::Pencil);

    check(
        original.selected() == 2,
        "Initial editable cell selected"
    );

    check(
        original.enterDigit(4) == ActionResult::Applied,
        "Record first pencil mark"
    );

    check(
        original.enterDigit(7) == ActionResult::Applied,
        "Record second pencil mark"
    );

    original.select(3);
    original.setMode(InputMode::Number);

    check(
        original.enterDigit(4) == ActionResult::Applied,
        "Record digit with automatic note removal"
    );

    check(
        original.board().cell(2).notes == 64,
        "Peer pencil mark removed"
    );

    check(
        original.enterDigit(5) == ActionResult::Applied,
        "Record conflicting player entry"
    );

    check(
        original.undo(),
        "Create redo history"
    );

    original.select(2);
    original.setMode(InputMode::Pencil);

    const auto saved = original.snapshot();

    check(saved.has_value(), "Export complete game snapshot");

    if (!saved)
        return EXIT_FAILURE;

    check(
        saved->history.undo.size() == 3,
        "Preserve undo history depth"
    );

    check(
        saved->history.redo.size() == 1,
        "Preserve redo history depth"
    );

    Game restored;

    check(
        restored.restore(*saved),
        "Restore into fresh game"
    );

    check(
        restored.active(),
        "Restored game is active"
    );

    check(
        sameBoard(original.board(), restored.board()),
        "Restore every cell and pencil mark exactly"
    );

    check(
        restored.selected() == 2,
        "Restore selected cell"
    );

    check(
        restored.mode() == InputMode::Pencil,
        "Restore pencil mode"
    );

    check(
        restored.autoRemoveNotes(),
        "Restore automatic note preference"
    );

    check(
        restored.snapshot() &&
        sameState(*saved, *restored.snapshot()),
        "Restore both history stacks exactly"
    );

    const bool originalRedo = original.redo();
    const bool restoredRedo = restored.redo();

    check(
        originalRedo && restoredRedo &&
        sameBoard(original.board(), restored.board()),
        "Redo restored transaction exactly"
    );

    check(
        restored.board().cell(3).value == 5,
        "Preserve conflicting historical entry"
    );

    bool undoMatch = true;

    while (original.canUndo()) {
        if (!original.undo() ||
            !restored.undo() ||
            !sameBoard(original.board(), restored.board())) {
            undoMatch = false;
            break;
        }
    }

    check(
        undoMatch && !restored.canUndo(),
        "Undo entire restored history"
    );

    bool redoMatch = true;

    while (original.canRedo()) {
        if (!original.redo() ||
            !restored.redo() ||
            !sameBoard(original.board(), restored.board())) {
            redoMatch = false;
            break;
        }
    }

    check(
        redoMatch && !restored.canRedo(),
        "Redo entire restored history"
    );

    check(
        restored.restore(*saved),
        "Restore previously captured snapshot again"
    );

    check(
        restored.hint() == ActionResult::Applied &&
        restored.board().cell(2).value == 4,
        "Restored solver provides correct hint"
    );

    check(
        restored.restore(*saved),
        "Restore before malformed-state tests"
    );

    GameSnapshot invalid = *saved;
    invalid.selected = CellCount;

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject invalid selected cell transactionally"
    );

    invalid = *saved;
    invalid.mode = static_cast<InputMode>(99);

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject invalid input mode transactionally"
    );

    invalid = *saved;
    invalid.history.clues[0] = 'x';

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject malformed original clues"
    );

    invalid = *saved;
    invalid.history.current.values[0] = '4';

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject changed immutable clue"
    );

    invalid = *saved;
    invalid.history.current.values[2] = 'x';

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject malformed player digit"
    );

    invalid = *saved;
    invalid.history.current.values.pop_back();

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject truncated board"
    );

    invalid = *saved;
    invalid.history.current.notes[2] = 512;

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject invalid pencil-mark mask"
    );

    invalid = *saved;
    invalid.history.current.notes[0] = 1;

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject pencil marks on a clue"
    );

    invalid = *saved;
    invalid.history.current.notes[3] = 1;

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject pencil marks on a filled cell"
    );

    invalid = *saved;
    invalid.history.undo.front().values[0] = '9';

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject corrupt undo snapshot"
    );

    invalid = *saved;
    invalid.history.redo.front().notes[3] = 512;

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject corrupt redo snapshot"
    );

    History ambiguous;
    ambiguous.load(std::string(CellCount, '0'));

    invalid = *saved;
    invalid.history = ambiguous.snapshot();

    check(
        rejectedWithoutChange(restored, invalid),
        "Reject ambiguous original puzzle"
    );

    Game limited(3);

    check(
        limited.load(Puzzle) == SolveStatus::Unique,
        "Load game with smaller history capacity"
    );

    check(
        rejectedWithoutChange(limited, *saved),
        "Reject combined undo and redo capacity overflow"
    );

    Game complete;

    check(
        complete.load(OneCell) == SolveStatus::Unique,
        "Load one-cell completion fixture"
    );

    check(
        complete.enterDigit(5) == ActionResult::Applied &&
        complete.status() == GameStatus::Completed,
        "Complete puzzle before saving"
    );

    Game completedRestore;

    const auto completedState = complete.snapshot();

    check(
        completedState &&
        completedRestore.restore(*completedState) &&
        completedRestore.status() == GameStatus::Completed,
        "Restore completed game without losing completion"
    );

    check(
        completedRestore.undo() &&
        completedRestore.status() == GameStatus::Playing,
        "Undo restored completed puzzle"
    );

    check(
        completedRestore.redo() &&
        completedRestore.status() == GameStatus::Completed,
        "Redo restored completed puzzle"
    );

    Game stress;

    check(
        stress.load(Puzzle) == SolveStatus::Unique,
        "Load full-capacity history fixture"
    );

    bool recorded = true;

    for (int i = 0; i < 1100; ++i) {
        if (stress.enterDigit(i % 2 + 1) !=
            ActionResult::Applied) {
            recorded = false;
            break;
        }
    }

    check(
        recorded && stress.undoCount() == 1000,
        "Respect existing 1000-transaction history limit"
    );

    bool undone = true;

    for (int i = 0; i < 200; ++i) {
        if (!stress.undo()) {
            undone = false;
            break;
        }
    }

    check(
        undone &&
        stress.undoCount() == 800 &&
        stress.redoCount() == 200,
        "Create full-capacity mixed history"
    );

    const auto stressState = stress.snapshot();

    Game stressRestore;

    check(
        stressState &&
        stressRestore.restore(*stressState) &&
        stressRestore.snapshot() &&
        sameState(
            *stressState,
            *stressRestore.snapshot()
        ),
        "Restore all 1000 historical transactions"
    );

    bool stressMatch = true;

    while (stress.canUndo()) {
        if (!stress.undo() ||
            !stressRestore.undo() ||
            !sameBoard(
                stress.board(),
                stressRestore.board()
            )) {
            stressMatch = false;
            break;
        }
    }

    check(
        stressMatch && !stressRestore.canUndo(),
        "Full-capacity restored undo sequence"
    );

    stressMatch = true;

    while (stress.canRedo()) {
        if (!stress.redo() ||
            !stressRestore.redo() ||
            !sameBoard(
                stress.board(),
                stressRestore.board()
            )) {
            stressMatch = false;
            break;
        }
    }

    check(
        stressMatch && !stressRestore.canRedo(),
        "Full-capacity restored redo sequence"
    );

    std::cout
        << "\n=== GAME SNAPSHOT TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n'
        << '\n';

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
