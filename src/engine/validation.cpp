// SPDX-License-Identifier: GPL-3.0-or-later

#include "validation.hpp"

#include <stdexcept>

namespace sudoku8020 {

bool ValidationResult::hasConflict(
    std::size_t index
) const {
    return conflicts.at(index) != NoConflict;
}

bool ValidationResult::hasConflict(
    std::size_t index,
    ConflictFlag flag
) const {
    return (conflicts.at(index) & flag) != 0;
}

bool arePeers(
    std::size_t first,
    std::size_t second
) {
    if (first >= CellCount || second >= CellCount) {
        throw std::out_of_range(
            "Sudoku peer index out of range"
        );
    }

    if (first == second) {
        return false;
    }

    return Board::rowOf(first)
            == Board::rowOf(second)
        || Board::columnOf(first)
            == Board::columnOf(second)
        || Board::boxOf(first)
            == Board::boxOf(second);
}

ValidationResult validate(
    const Board& board,
    ValueSource source
) noexcept {
    ValidationResult result;

    std::array<Digit, CellCount> values{};

    for (std::size_t i = 0; i < CellCount; ++i) {
        const auto& cell = board.cells()[i];

        values[i] =
            source == ValueSource::OriginalClues
                ? cell.clue
                : cell.value;

        if (values[i] == 0) {
            ++result.emptyCount;
        }
    }

    for (std::size_t first = 0;
         first < CellCount;
         ++first) {

        if (values[first] == 0) {
            continue;
        }

        for (std::size_t second = first + 1;
             second < CellCount;
             ++second) {

            if (values[first] != values[second]) {
                continue;
            }

            std::uint8_t flags = NoConflict;

            if (Board::rowOf(first)
                == Board::rowOf(second)) {
                flags |= RowConflict;
            }

            if (Board::columnOf(first)
                == Board::columnOf(second)) {
                flags |= ColumnConflict;
            }

            if (Board::boxOf(first)
                == Board::boxOf(second)) {
                flags |= BoxConflict;
            }

            result.conflicts[first] |= flags;
            result.conflicts[second] |= flags;
        }
    }

    for (const auto flags : result.conflicts) {
        if (flags != NoConflict) {
            ++result.conflictCount;
        }
    }

    return result;
}

} // namespace sudoku8020
