// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "board.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace sudoku8020 {

enum class ValueSource {
    OriginalClues,
    CurrentValues
};

enum ConflictFlag : std::uint8_t {
    NoConflict     = 0,
    RowConflict    = 1,
    ColumnConflict = 2,
    BoxConflict    = 4
};

enum class BoardStatus {
    Incomplete,
    Conflicting,
    Solved
};

struct ValidationResult {
    std::array<std::uint8_t, CellCount> conflicts{};

    std::size_t conflictCount = 0;
    std::size_t emptyCount = 0;

    bool valid() const noexcept {
        return conflictCount == 0;
    }

    bool complete() const noexcept {
        return emptyCount == 0;
    }

    bool solved() const noexcept {
        return valid() && complete();
    }

    BoardStatus status() const noexcept {
        if (!valid()) {
            return BoardStatus::Conflicting;
        }

        return complete()
            ? BoardStatus::Solved
            : BoardStatus::Incomplete;
    }

    bool hasConflict(std::size_t index) const;

    bool hasConflict(
        std::size_t index,
        ConflictFlag flag
    ) const;
};

ValidationResult validate(
    const Board& board,
    ValueSource source = ValueSource::CurrentValues
) noexcept;

bool arePeers(
    std::size_t first,
    std::size_t second
);

} // namespace sudoku8020
