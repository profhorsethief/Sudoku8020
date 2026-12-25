// SPDX-License-Identifier: GPL-3.0-or-later

#include "candidates.hpp"

#include <stdexcept>

namespace sudoku8020 {

NoteMask digitMask(int digit) noexcept {
    if (digit < 1 || digit > 9) {
        return 0;
    }

    return static_cast<NoteMask>(
        1u << (digit - 1)
    );
}

std::size_t noteCount(NoteMask mask) noexcept {
    mask &= AllNotes;

    std::size_t count = 0;

    while (mask != 0) {
        mask = static_cast<NoteMask>(
            mask & (mask - 1)
        );

        ++count;
    }

    return count;
}

bool containsDigit(
    NoteMask mask,
    int digit
) noexcept {
    return (mask & digitMask(digit)) != 0;
}

NoteMask candidateMask(
    const Board& board,
    std::size_t index,
    ValueSource source
) {
    const auto& target = board.cell(index);

    const auto targetValue =
        source == ValueSource::OriginalClues
            ? target.clue
            : target.value;

    if (targetValue != 0) {
        return 0;
    }

    NoteMask used = 0;

    for (std::size_t i = 0; i < CellCount; ++i) {
        if (!arePeers(index, i)) {
            continue;
        }

        const auto& peer = board.cells()[i];

        const auto value =
            source == ValueSource::OriginalClues
                ? peer.clue
                : peer.value;

        used |= digitMask(value);
    }

    return static_cast<NoteMask>(
        AllNotes & ~used
    );
}

std::array<NoteMask, CellCount> allCandidates(
    const Board& board,
    ValueSource source
) {
    std::array<NoteMask, CellCount> result{};

    for (std::size_t i = 0; i < CellCount; ++i) {
        result[i] = candidateMask(
            board,
            i,
            source
        );
    }

    return result;
}

std::size_t removePeerNotes(
    Board& board,
    std::size_t index
) {
    const auto value = board.cell(index).value;

    if (value == 0) {
        return 0;
    }

    const auto bit = digitMask(value);

    std::size_t changed = 0;

    for (std::size_t i = 0; i < CellCount; ++i) {
        if (!arePeers(index, i)) {
            continue;
        }

        const auto& peer = board.cell(i);

        if (peer.fixed() || !peer.empty()) {
            continue;
        }

        if ((peer.notes & bit) == 0) {
            continue;
        }

        const auto next = static_cast<NoteMask>(
            peer.notes & ~bit
        );

        if (board.setNotes(i, next)
            == EditResult::Changed) {
            ++changed;
        }
    }

    return changed;
}

} // namespace sudoku8020
