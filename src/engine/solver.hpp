// SPDX-License-Identifier: GPL-3.0-or-later
//
// Native exact-cover Sudoku solver.
// Algorithm X with Dancing Links, Donald E. Knuth.
// Open Sudoku provides the upstream project context.

#pragma once

#include "board.hpp"
#include "validation.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace sudoku8020 {

enum class SolveStatus {
    Invalid,
    Unsolvable,
    Unique,
    Multiple
};

struct SolveResult {
    SolveStatus status = SolveStatus::Invalid;

    std::size_t solutionCount = 0;

    std::string solution;
    std::string secondSolution;

    std::uint64_t searchNodes = 0;

    bool hasSolution() const noexcept {
        return solutionCount != 0;
    }

    bool unique() const noexcept {
        return status == SolveStatus::Unique;
    }
};

class Solver {
public:
    SolveResult solve(
        std::string_view puzzle
    ) const;

    SolveResult solve(
        const Board& board,
        ValueSource source =
            ValueSource::OriginalClues
    ) const;
};

} // namespace sudoku8020
