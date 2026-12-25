// SPDX-License-Identifier: GPL-3.0-or-later
//
// Sudoku8020 native board model.
// Based on the Open Sudoku game architecture.
// See docs/UPSTREAM.md for upstream provenance.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace sudoku8020 {

using Digit = std::uint8_t;
using NoteMask = std::uint16_t;

constexpr std::size_t BoardSize = 9;
constexpr std::size_t CellCount = 81;
constexpr NoteMask AllNotes = 0x01FF;

struct Cell {
    Digit clue = 0;
    Digit value = 0;
    NoteMask notes = 0;

    bool fixed() const noexcept {
        return clue != 0;
    }

    bool empty() const noexcept {
        return value == 0;
    }
};

enum class EditResult {
    Changed,
    Unchanged,
    InvalidIndex,
    InvalidValue,
    FixedCell,
    FilledCell,
    InvalidMask
};

class Board {
public:
    Board() = default;

    bool load(std::string_view puzzle) noexcept;

    const Cell& cell(std::size_t index) const;

    const Cell& cell(
        std::size_t row,
        std::size_t column
    ) const;

    const std::array<Cell, CellCount>&
    cells() const noexcept;

    EditResult setValue(
        std::size_t index,
        int value
    ) noexcept;

    EditResult clear(
        std::size_t index
    ) noexcept;

    EditResult setNotes(
        std::size_t index,
        unsigned int mask
    ) noexcept;

    EditResult toggleNote(
        std::size_t index,
        int digit
    ) noexcept;

    EditResult clearNotes(
        std::size_t index
    ) noexcept;

    void reset() noexcept;

    std::string cluesString() const;
    std::string valuesString() const;

    std::size_t clueCount() const noexcept;
    std::size_t emptyCount() const noexcept;

    bool filled() const noexcept;

    static std::size_t indexOf(
        std::size_t row,
        std::size_t column
    );

    static std::size_t rowOf(
        std::size_t index
    );

    static std::size_t columnOf(
        std::size_t index
    );

    static std::size_t boxOf(
        std::size_t index
    );

private:
    std::array<Cell, CellCount> cells_{};
};

} // namespace sudoku8020
