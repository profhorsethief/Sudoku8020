// SPDX-License-Identifier: GPL-3.0-or-later

#include "board.hpp"

#include <algorithm>
#include <stdexcept>

namespace sudoku8020 {

bool Board::load(std::string_view puzzle) noexcept {
    if (puzzle.size() != CellCount) {
        return false;
    }

    std::array<Cell, CellCount> next{};

    for (std::size_t i = 0; i < CellCount; ++i) {
        const char ch = puzzle[i];

        if (ch < '0' || ch > '9') {
            return false;
        }

        const auto digit =
            static_cast<Digit>(ch - '0');

        next[i] = Cell{digit, digit, 0};
    }

    cells_ = next;
    return true;
}

const Cell& Board::cell(std::size_t index) const {
    return cells_.at(index);
}

const Cell& Board::cell(
    std::size_t row,
    std::size_t column
) const {
    return cell(indexOf(row, column));
}

const std::array<Cell, CellCount>&
Board::cells() const noexcept {
    return cells_;
}

EditResult Board::setValue(
    std::size_t index,
    int value
) noexcept {
    if (index >= CellCount) {
        return EditResult::InvalidIndex;
    }

    if (value < 0 || value > 9) {
        return EditResult::InvalidValue;
    }

    auto& target = cells_[index];

    if (target.fixed()) {
        return EditResult::FixedCell;
    }

    const auto digit = static_cast<Digit>(value);

    if (target.value == digit && target.notes == 0) {
        return EditResult::Unchanged;
    }

    target.value = digit;
    target.notes = 0;

    return EditResult::Changed;
}

EditResult Board::clear(
    std::size_t index
) noexcept {
    return setValue(index, 0);
}

EditResult Board::setNotes(
    std::size_t index,
    unsigned int mask
) noexcept {
    if (index >= CellCount) {
        return EditResult::InvalidIndex;
    }

    if (mask > AllNotes) {
        return EditResult::InvalidMask;
    }

    auto& target = cells_[index];

    if (target.fixed()) {
        return EditResult::FixedCell;
    }

    if (!target.empty()) {
        return EditResult::FilledCell;
    }

    if (target.notes == mask) {
        return EditResult::Unchanged;
    }

    target.notes = static_cast<NoteMask>(mask);

    return EditResult::Changed;
}

EditResult Board::toggleNote(
    std::size_t index,
    int digit
) noexcept {
    if (index >= CellCount) {
        return EditResult::InvalidIndex;
    }

    if (digit < 1 || digit > 9) {
        return EditResult::InvalidValue;
    }

    const auto bit =
        static_cast<NoteMask>(1u << (digit - 1));

    return setNotes(
        index,
        cells_[index].notes ^ bit
    );
}

EditResult Board::clearNotes(
    std::size_t index
) noexcept {
    return setNotes(index, 0);
}

void Board::reset() noexcept {
    for (auto& target : cells_) {
        target.value = target.clue;
        target.notes = 0;
    }
}

std::string Board::cluesString() const {
    std::string result;
    result.reserve(CellCount);

    for (const auto& target : cells_) {
        result.push_back(
            static_cast<char>('0' + target.clue)
        );
    }

    return result;
}

std::string Board::valuesString() const {
    std::string result;
    result.reserve(CellCount);

    for (const auto& target : cells_) {
        result.push_back(
            static_cast<char>('0' + target.value)
        );
    }

    return result;
}

std::size_t Board::clueCount() const noexcept {
    return static_cast<std::size_t>(
        std::count_if(
            cells_.begin(),
            cells_.end(),
            [](const Cell& target) {
                return target.fixed();
            }
        )
    );
}

std::size_t Board::emptyCount() const noexcept {
    return static_cast<std::size_t>(
        std::count_if(
            cells_.begin(),
            cells_.end(),
            [](const Cell& target) {
                return target.empty();
            }
        )
    );
}

bool Board::filled() const noexcept {
    return emptyCount() == 0;
}

std::size_t Board::indexOf(
    std::size_t row,
    std::size_t column
) {
    if (row >= BoardSize || column >= BoardSize) {
        throw std::out_of_range(
            "Sudoku coordinates out of range"
        );
    }

    return row * BoardSize + column;
}

std::size_t Board::rowOf(std::size_t index) {
    if (index >= CellCount) {
        throw std::out_of_range(
            "Sudoku index out of range"
        );
    }

    return index / BoardSize;
}

std::size_t Board::columnOf(std::size_t index) {
    if (index >= CellCount) {
        throw std::out_of_range(
            "Sudoku index out of range"
        );
    }

    return index % BoardSize;
}

std::size_t Board::boxOf(std::size_t index) {
    return (rowOf(index) / 3) * 3
        + columnOf(index) / 3;
}

} // namespace sudoku8020
