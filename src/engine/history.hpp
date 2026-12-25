// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "board.hpp"

#include <cstddef>
#include <deque>
#include <string_view>
#include <vector>

namespace sudoku8020 {

struct BoardSnapshot {
    std::string values;
    std::array<NoteMask, CellCount> notes{};
};

struct HistorySnapshot {
    std::string clues;

    BoardSnapshot current;

    std::vector<BoardSnapshot> undo;
    std::vector<BoardSnapshot> redo;
};

class History {
public:
    static constexpr std::size_t DefaultLimit = 1000;

    explicit History(
        std::size_t limit = DefaultLimit
    );

    bool load(std::string_view puzzle);

    const Board& board() const noexcept;

    EditResult setValue(
        std::size_t index,
        int value,
        bool autoRemoveNotes = false
    );

    EditResult clear(std::size_t index);

    EditResult setNotes(
        std::size_t index,
        unsigned int mask
    );

    EditResult toggleNote(
        std::size_t index,
        int digit
    );

    EditResult clearNotes(std::size_t index);

    bool reset();

    bool undo();
    bool redo();

    bool canUndo() const noexcept;
    bool canRedo() const noexcept;

    std::size_t undoCount() const noexcept;
    std::size_t redoCount() const noexcept;
    std::size_t limit() const noexcept;

    void clearHistory() noexcept;

    HistorySnapshot snapshot() const;

    bool restore(
        const HistorySnapshot& state
    );

private:
    Board board_;

    std::deque<Board> undo_;
    std::deque<Board> redo_;

    std::size_t limit_;

    void remember(const Board& previous);

    EditResult commit(
        const Board& next,
        EditResult result
    );
};

} // namespace sudoku8020
