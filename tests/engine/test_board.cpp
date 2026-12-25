// SPDX-License-Identifier: GPL-3.0-or-later

#include "board.hpp"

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

template<typename Function>
bool throwsOutOfRange(Function function) {
    try {
        function();
    } catch (const std::out_of_range&) {
        return true;
    }

    return false;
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

    Board board;

    check(
        board.emptyCount() == 81,
        "Default board contains 81 empty cells"
    );

    check(
        board.clueCount() == 0,
        "Default board contains no clues"
    );

    check(
        board.load(puzzle),
        "Load valid puzzle format"
    );

    check(
        board.cluesString() == puzzle,
        "Original clues serialize correctly"
    );

    check(
        board.valuesString() == puzzle,
        "Initial values match original clues"
    );

    check(
        board.clueCount() == 30,
        "Correct clue count"
    );

    check(
        board.emptyCount() == 51,
        "Correct empty-cell count"
    );

    check(
        board.cell(0).fixed(),
        "Original clue marked fixed"
    );

    check(
        !board.cell(2).fixed(),
        "Blank cell marked editable"
    );

    check(
        board.cell(0, 1).value == 3,
        "Row and column cell access"
    );

    check(
        board.setValue(0, 9) == EditResult::FixedCell,
        "Reject overwrite of original clue"
    );

    check(
        board.clear(0) == EditResult::FixedCell,
        "Reject clearing original clue"
    );

    check(
        board.cell(0).value == 5,
        "Original clue remains unchanged"
    );

    check(
        board.setValue(2, 4) == EditResult::Changed,
        "Enter value into editable cell"
    );

    check(
        board.cell(2).value == 4,
        "Player value stored correctly"
    );

    check(
        board.cell(2).clue == 0,
        "Player entry does not become a clue"
    );

    check(
        board.setValue(2, 4) == EditResult::Unchanged,
        "Repeated entry is a no-op"
    );

    check(
        board.emptyCount() == 50,
        "Empty count updates after entry"
    );

    check(
        board.setValue(2, 10) == EditResult::InvalidValue,
        "Reject value above nine"
    );

    check(
        board.setValue(2, -1) == EditResult::InvalidValue,
        "Reject negative value"
    );

    check(
        board.setValue(81, 4) == EditResult::InvalidIndex,
        "Reject out-of-range index"
    );

    check(
        board.cell(2).value == 4,
        "Rejected edits preserve existing value"
    );

    check(
        board.clear(2) == EditResult::Changed,
        "Clear editable cell"
    );

    check(
        board.clear(2) == EditResult::Unchanged,
        "Clearing empty cell is a no-op"
    );

    check(
        board.cell(2).empty(),
        "Cleared cell is empty"
    );

    check(
        board.setValue(2, 5) == EditResult::Changed,
        "Conflicting entry permitted for later validation"
    );

    const auto before = board.valuesString();

    check(
        !board.load("123"),
        "Reject short puzzle"
    );

    check(
        !board.load(std::string(82, '0')),
        "Reject oversized puzzle"
    );

    check(
        !board.load(std::string(81, 'x')),
        "Reject nonnumeric puzzle"
    );

    check(
        board.valuesString() == before,
        "Malformed loads preserve active board"
    );

    check(
        board.cluesString() == puzzle,
        "Malformed loads preserve original clues"
    );

    board.reset();

    check(
        board.valuesString() == puzzle,
        "Reset restores original puzzle"
    );

    check(
        Board::indexOf(8, 8) == 80,
        "Final cell index"
    );

    check(
        Board::rowOf(31) == 3,
        "Row calculation"
    );

    check(
        Board::columnOf(31) == 4,
        "Column calculation"
    );

    check(
        Board::boxOf(31) == 4,
        "Box calculation"
    );

    bool coordinatesValid = true;

    for (std::size_t i = 0; i < CellCount; ++i) {
        if (Board::indexOf(
                Board::rowOf(i),
                Board::columnOf(i)
            ) != i) {
            coordinatesValid = false;
        }

        if (Board::boxOf(i) >= BoardSize) {
            coordinatesValid = false;
        }
    }

    check(
        coordinatesValid,
        "All 81 coordinate mappings verified"
    );

    check(
        throwsOutOfRange([&] {
            board.cell(81);
        }),
        "Invalid cell access throws"
    );

    check(
        throwsOutOfRange([] {
            Board::indexOf(9, 0);
        }),
        "Invalid row throws"
    );

    check(
        throwsOutOfRange([] {
            Board::indexOf(0, 9);
        }),
        "Invalid column throws"
    );

    check(
        throwsOutOfRange([] {
            Board::boxOf(81);
        }),
        "Invalid box lookup throws"
    );

    Board copy = board;
    copy.setValue(2, 4);

    check(
        board.cell(2).value == 0,
        "Board copies are independent"
    );

    check(
        copy.cell(2).value == 4,
        "Copied board accepts edits"
    );

    check(
        !board.filled(),
        "Incomplete board not marked filled"
    );

    check(
        board.load(solution),
        "Load completed board"
    );

    check(
        board.filled(),
        "Completed board marked filled"
    );

    check(
        board.emptyCount() == 0,
        "Completed board contains no blanks"
    );

    check(
        board.clueCount() == 81,
        "Fully populated input contains 81 clues"
    );

    check(
        board.load(std::string(81, '0')),
        "Load empty puzzle"
    );

    check(
        board.emptyCount() == 81,
        "Empty puzzle replaces previous board"
    );

    std::cout
        << "\n=== BOARD TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n'
        << "Cell size: " << sizeof(Cell)
        << " bytes\n"
        << "Board size: " << sizeof(Board)
        << " bytes\n";

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
