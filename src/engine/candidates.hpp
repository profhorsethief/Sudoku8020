// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "board.hpp"
#include "validation.hpp"

#include <array>
#include <cstddef>

namespace sudoku8020 {

NoteMask digitMask(int digit) noexcept;

std::size_t noteCount(NoteMask mask) noexcept;

bool containsDigit(
    NoteMask mask,
    int digit
) noexcept;

NoteMask candidateMask(
    const Board& board,
    std::size_t index,
    ValueSource source = ValueSource::CurrentValues
);

std::array<NoteMask, CellCount> allCandidates(
    const Board& board,
    ValueSource source = ValueSource::CurrentValues
);

std::size_t removePeerNotes(
    Board& board,
    std::size_t index
);

} // namespace sudoku8020
