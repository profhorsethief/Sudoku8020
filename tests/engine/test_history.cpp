// SPDX-License-Identifier: GPL-3.0-or-later

#include "history.hpp"
#include "candidates.hpp"
#include "validation.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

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

bool sameBoard(
    const Board& first,
    const Board& second
) {
    for (std::size_t i = 0; i < CellCount; ++i) {
        const auto& a = first.cell(i);
        const auto& b = second.cell(i);

        if (a.clue != b.clue
            || a.value != b.value
            || a.notes != b.notes) {
            return false;
        }
    }

    return true;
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

    History history;

    check(history.limit() == 1000,
          "Default history limit");

    check(!history.canUndo(),
          "Initial undo unavailable");

    check(!history.canRedo(),
          "Initial redo unavailable");

    check(!history.undo(),
          "Empty undo is harmless");

    check(!history.redo(),
          "Empty redo is harmless");

    check(history.load(puzzle),
          "Load puzzle into history engine");

    check(history.board().cluesString() == puzzle,
          "Original puzzle preserved");

    check(history.setValue(2, 4)
              == EditResult::Changed,
          "Record number entry");

    check(history.undoCount() == 1,
          "Number entry creates one transaction");

    check(history.board().cell(2).value == 4,
          "Number entry applied");

    check(history.undo(),
          "Undo number entry");

    check(history.board().cell(2).value == 0,
          "Undo restores blank cell");

    check(history.redoCount() == 1,
          "Undo creates redo entry");

    check(history.redo(),
          "Redo number entry");

    check(history.board().cell(2).value == 4,
          "Redo restores entered value");

    check(!history.canRedo(),
          "Redo stack exhausted");

    const auto count = history.undoCount();

    check(history.setValue(2, 4)
              == EditResult::Unchanged,
          "Repeated entry is unchanged");

    check(history.undoCount() == count,
          "Unchanged entry consumes no history");

    check(history.setValue(0, 9)
              == EditResult::FixedCell,
          "Reject fixed-clue edit");

    check(history.setValue(81, 9)
              == EditResult::InvalidIndex,
          "Reject invalid cell index");

    check(history.setValue(2, 10)
              == EditResult::InvalidValue,
          "Reject invalid digit");

    check(history.undoCount() == count,
          "Rejected edits consume no history");

    history.undo();

    check(history.setValue(0, 9)
              == EditResult::FixedCell,
          "Rejected edit after undo");

    check(history.canRedo(),
          "Rejected edit preserves redo");

    check(history.clear(2)
              == EditResult::Unchanged,
          "No-op clear after undo");

    check(history.canRedo(),
          "No-op clear preserves redo");

    check(history.setValue(2, 1)
              == EditResult::Changed,
          "New move after undo");

    check(!history.canRedo(),
          "New move discards obsolete redo");

    history.clear(2);

    check(history.setNotes(2, AllNotes)
              == EditResult::Changed,
          "Record pencil marks");

    check(history.toggleNote(2, 5)
              == EditResult::Changed,
          "Record pencil-mark toggle");

    check(!containsDigit(
              history.board().cell(2).notes,
              5
          ),
          "Toggle removes selected mark");

    history.undo();

    check(history.board().cell(2).notes == AllNotes,
          "Undo restores removed pencil mark");

    history.redo();

    check(noteCount(history.board().cell(2).notes) == 8,
          "Redo restores modified pencil marks");

    const Board beforeEntry = history.board();

    history.setValue(2, 4);

    check(history.board().cell(2).notes == 0,
          "Number entry clears pencil marks");

    history.undo();

    check(sameBoard(history.board(), beforeEntry),
          "Undo restores value and pencil marks");

    history.redo();

    check(history.board().cell(2).value == 4,
          "Redo restores filled cell");

    check(history.board().cell(2).notes == 0,
          "Redo clears restored pencil marks");

    history.load(std::string(81, '0'));

    for (std::size_t i = 0; i < CellCount; ++i) {
        history.setNotes(i, AllNotes);
    }

    history.clearHistory();

    const Board beforePeers = history.board();

    check(history.setValue(40, 5, true)
              == EditResult::Changed,
          "Entry with automatic peer-note removal");

    check(history.undoCount() == 1,
          "All peer changes form one transaction");

    std::size_t changedPeers = 0;
    bool nonPeersPreserved = true;

    for (std::size_t i = 0; i < CellCount; ++i) {
        if (i == 40) {
            continue;
        }

        if (arePeers(40, i)) {
            if (history.board().cell(i).notes
                == (AllNotes & ~digitMask(5))) {
                ++changedPeers;
            }
        } else {
            nonPeersPreserved &=
                history.board().cell(i).notes
                    == AllNotes;
        }
    }

    check(changedPeers == 20,
          "Exactly 20 peer cells updated");

    check(nonPeersPreserved,
          "Non-peer pencil marks preserved");

    const Board afterPeers = history.board();

    history.undo();

    check(sameBoard(history.board(), beforePeers),
          "Single undo restores all 81 cells exactly");

    history.redo();

    check(sameBoard(history.board(), afterPeers),
          "Single redo restores entire transaction");

    history.undo();

    history.setValue(40, 5, false);

    check(history.board().cell(39).notes == AllNotes,
          "Automatic removal can be disabled");

    history.load(puzzle);

    history.setValue(2, 4);
    history.setNotes(3, AllNotes);

    const Board beforeReset = history.board();

    check(history.reset(),
          "Reset creates reversible transaction");

    check(history.board().valuesString() == puzzle,
          "Reset restores original clues");

    check(history.board().cell(3).notes == 0,
          "Reset removes pencil marks");

    check(!history.reset(),
          "Repeated reset is unchanged");

    history.undo();

    check(sameBoard(history.board(), beforeReset),
          "Undo restores pre-reset game");

    history.redo();

    check(history.board().valuesString() == puzzle,
          "Redo restores reset board");

    history.undo();

    const auto undoBeforeLoad = history.undoCount();
    const auto redoBeforeLoad = history.redoCount();
    const Board beforeBadLoad = history.board();

    check(!history.load("123"),
          "Reject malformed replacement puzzle");

    check(sameBoard(history.board(), beforeBadLoad),
          "Malformed load preserves board");

    check(history.undoCount() == undoBeforeLoad,
          "Malformed load preserves undo");

    check(history.redoCount() == redoBeforeLoad,
          "Malformed load preserves redo");

    check(history.load(std::string(81, '0')),
          "Load replacement puzzle");

    check(!history.canUndo() && !history.canRedo(),
          "New puzzle clears both history stacks");

    History limited(3);

    for (int digit = 1; digit <= 5; ++digit) {
        limited.setValue(0, digit);
    }

    check(limited.undoCount() == 3,
          "History respects configured limit");

    limited.undo();
    limited.undo();
    limited.undo();

    check(limited.board().cell(0).value == 2,
          "Oldest retained snapshot restored");

    check(!limited.undo(),
          "Evicted history cannot be restored");

    check(limited.redoCount() == 3,
          "Redo count respects retained history");

    limited.redo();
    limited.redo();
    limited.redo();

    check(limited.board().cell(0).value == 5,
          "Redo restores latest retained state");

    check(!limited.redo(),
          "Bounded redo exhausted");

    bool rejectedLimit = false;

    try {
        History invalid(0);
    } catch (const std::invalid_argument&) {
        rejectedLimit = true;
    }

    check(rejectedLimit,
          "Reject zero history capacity");

    History stress;

    std::vector<Board> snapshots;

    snapshots.push_back(stress.board());

    bool recorded = true;

    for (std::size_t i = 0; i < 1000; ++i) {
        const auto index = i % CellCount;

        const int digit =
            static_cast<int>(i % 9) + 1;

        recorded &=
            stress.toggleNote(index, digit)
                == EditResult::Changed;

        snapshots.push_back(stress.board());
    }

    check(recorded,
          "Record 1000 deterministic transactions");

    check(stress.undoCount() == 1000,
          "Full default history capacity");

    bool undoCorrect = true;

    for (std::size_t i = 1000; i > 0; --i) {
        undoCorrect &= stress.undo();

        undoCorrect &= sameBoard(
            stress.board(),
            snapshots[i - 1]
        );
    }

    check(undoCorrect,
          "All 1000 undo snapshots match exactly");

    check(!stress.canUndo(),
          "Stress-test undo exhausted");

    bool redoCorrect = true;

    for (std::size_t i = 1; i <= 1000; ++i) {
        redoCorrect &= stress.redo();

        redoCorrect &= sameBoard(
            stress.board(),
            snapshots[i]
        );
    }

    check(redoCorrect,
          "All 1000 redo snapshots match exactly");

    check(!stress.canRedo(),
          "Stress-test redo exhausted");

    const Board finalStress = stress.board();

    stress.clearHistory();

    check(!stress.canUndo() && !stress.canRedo(),
          "Explicit history clearing");

    check(sameBoard(stress.board(), finalStress),
          "Clearing history preserves current board");

    history.load(puzzle);

    for (std::size_t i = 0; i < CellCount; ++i) {
        if (!history.board().cell(i).fixed()) {
            history.setValue(
                i,
                solution[i] - '0'
            );
        }
    }

    check(validate(history.board()).solved(),
          "Complete puzzle through transactions");

    check(history.undoCount() == 51,
          "One transaction per editable cell");

    history.undo();

    check(!validate(history.board()).solved(),
          "Undo can reopen completed puzzle");

    history.redo();

    check(validate(history.board()).solved(),
          "Redo restores completed puzzle");

    check(history.board().cluesString() == puzzle,
          "History preserves immutable clues");

    std::cout
        << "\n=== TRANSACTION HISTORY TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n'
        << "Stress transactions: 1000\n"
        << "Stress undo operations: 1000\n"
        << "Stress redo operations: 1000\n"
        << "Snapshot payload: "
        << sizeof(Board) * History::DefaultLimit
        << " bytes\n";

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
