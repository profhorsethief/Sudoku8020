// SPDX-License-Identifier: GPL-3.0-or-later

#include "board.hpp"
#include "validation.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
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

Board blankBoard() {
    Board board;

    if (!board.load(std::string(81, '0'))) {
        throw std::runtime_error(
            "Could not create empty board"
        );
    }

    return board;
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

    Board board = blankBoard();

    auto result = validate(board);

    check(result.valid(),
          "Empty board has no conflicts");

    check(result.emptyCount == 81,
          "Empty board has 81 blanks");

    check(!result.complete(),
          "Empty board is incomplete");

    check(!result.solved(),
          "Empty board is not solved");

    check(result.status() == BoardStatus::Incomplete,
          "Empty board status");

    check(result.conflictCount == 0,
          "Empty board conflict count");

    board.load(puzzle);
    result = validate(board);

    check(result.valid(),
          "Original puzzle is conflict-free");

    check(result.emptyCount == 51,
          "Original puzzle blank count");

    check(!result.solved(),
          "Original puzzle is not solved");

    board.setValue(2, 5);
    result = validate(board);

    check(!result.valid(),
          "Detect conflicting player entry");

    check(result.conflictCount == 2,
          "Count both conflicting cells");

    check(result.hasConflict(0),
          "Mark original clue in conflict");

    check(result.hasConflict(2),
          "Mark player entry in conflict");

    check(!result.hasConflict(1),
          "Unrelated cell remains unmarked");

    check(result.hasConflict(2, RowConflict),
          "Detect row conflict");

    check(result.hasConflict(2, BoxConflict),
          "Detect overlapping box conflict");

    check(!result.hasConflict(2, ColumnConflict),
          "Do not invent column conflict");

    check(result.status() == BoardStatus::Conflicting,
          "Conflicting board status");

    auto clues = validate(
        board,
        ValueSource::OriginalClues
    );

    check(clues.valid(),
          "Original clues unaffected by player error");

    check(clues.emptyCount == 51,
          "Clue validation ignores player entries");

    board.clear(2);

    check(validate(board).valid(),
          "Clearing entry removes conflicts");

    board = blankBoard();
    board.setValue(0, 7);
    board.setValue(8, 7);

    result = validate(board);

    check(result.conflictCount == 2,
          "Row-only conflict count");

    check(result.conflicts[0] == RowConflict,
          "Row-only conflict classification");

    board = blankBoard();
    board.setValue(0, 7);
    board.setValue(72, 7);

    result = validate(board);

    check(result.conflictCount == 2,
          "Column-only conflict count");

    check(result.conflicts[0] == ColumnConflict,
          "Column-only conflict classification");

    board = blankBoard();
    board.setValue(0, 7);
    board.setValue(10, 7);

    result = validate(board);

    check(result.conflictCount == 2,
          "Box-only conflict count");

    check(result.conflicts[0] == BoxConflict,
          "Box-only conflict classification");

    board = blankBoard();
    board.setValue(0, 7);
    board.setValue(1, 7);
    board.setValue(9, 7);

    result = validate(board);

    check(result.conflictCount == 3,
          "Count unique cells, not conflict pairs");

    check(
        result.conflicts[0] ==
            (RowConflict | ColumnConflict | BoxConflict),
        "Combine all three conflict flags"
    );

    board = blankBoard();
    board.setValue(0, 7);
    board.setValue(40, 7);

    check(validate(board).valid(),
          "Equal digits in unrelated cells are legal");

    board.load("55" + std::string(79, '0'));

    check(
        !validate(
            board,
            ValueSource::OriginalClues
        ).valid(),
        "Detect contradictory original clues"
    );

    board.load(solution);
    result = validate(board);

    check(result.valid(),
          "Completed solution is valid");

    check(result.complete(),
          "Completed solution contains no blanks");

    check(result.solved(),
          "Completed solution is solved");

    check(result.status() == BoardStatus::Solved,
          "Solved board status");

    std::string incorrect = solution;
    incorrect[0] = incorrect[1];

    board.load(incorrect);
    result = validate(board);

    check(result.complete(),
          "Incorrect full board is still filled");

    check(!result.valid(),
          "Incorrect full board is invalid");

    check(!result.solved(),
          "Incorrect full board is not solved");

    check(result.status() == BoardStatus::Conflicting,
          "Incorrect full board conflict status");

    board.load(puzzle);

    for (std::size_t i = 0; i < CellCount; ++i) {
        if (!board.cell(i).fixed()) {
            board.setValue(i, solution[i] - '0');
        }
    }

    check(validate(board).solved(),
          "Player-completed puzzle is solved");

    check(board.cluesString() == puzzle,
          "Completion preserves original clues");

    check(
        !validate(
            board,
            ValueSource::OriginalClues
        ).solved(),
        "Original incomplete clues remain incomplete"
    );

    check(arePeers(0, 8),
          "Row peer detection");

    check(arePeers(0, 72),
          "Column peer detection");

    check(arePeers(0, 10),
          "Box peer detection");

    check(!arePeers(0, 40),
          "Unrelated cell detection");

    check(!arePeers(0, 0),
          "Cell is not its own peer");

    bool peerCountsValid = true;
    bool peerSymmetryValid = true;

    for (std::size_t i = 0; i < CellCount; ++i) {
        std::size_t count = 0;

        for (std::size_t j = 0; j < CellCount; ++j) {
            if (arePeers(i, j)) {
                ++count;
            }

            if (arePeers(i, j) != arePeers(j, i)) {
                peerSymmetryValid = false;
            }
        }

        if (count != 20) {
            peerCountsValid = false;
        }
    }

    check(peerCountsValid,
          "Every cell has exactly 20 distinct peers");

    check(peerSymmetryValid,
          "All 6561 peer relationships are symmetric");

    bool rejectedIndex = false;

    try {
        arePeers(0, 81);
    } catch (const std::out_of_range&) {
        rejectedIndex = true;
    }

    check(rejectedIndex,
          "Reject invalid peer index");

    rejectedIndex = false;

    try {
        result.hasConflict(81);
    } catch (const std::out_of_range&) {
        rejectedIndex = true;
    }

    check(rejectedIndex,
          "Reject invalid conflict lookup");

    board.load(puzzle);
    board.setValue(2, 5);

    const auto before = board.valuesString();

    validate(board);

    check(board.valuesString() == before,
          "Validation never modifies the board");

    std::cout
        << "\n=== VALIDATION TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n';

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
