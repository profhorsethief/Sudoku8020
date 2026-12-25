// SPDX-License-Identifier: GPL-3.0-or-later

#include "history.hpp"
#include "candidates.hpp"

#include <stdexcept>

namespace sudoku8020 {

namespace {

BoardSnapshot encodeBoard(const Board& board)
{
    BoardSnapshot result;

    result.values = board.valuesString();

    for (std::size_t i = 0; i < CellCount; ++i) {
        result.notes[i] = board.cell(i).notes;
    }

    return result;
}

bool decodeBoard(
    const Board& clues,
    const BoardSnapshot& state,
    Board& output
)
{
    if (state.values.size() != CellCount)
        return false;

    Board next = clues;

    for (std::size_t i = 0; i < CellCount; ++i) {
        const char digit = state.values[i];
        const NoteMask notes = state.notes[i];

        if (digit < '0' || digit > '9')
            return false;

        if (notes > AllNotes)
            return false;

        const int value = digit - '0';

        if (value != 0 && notes != 0)
            return false;

        if (clues.cell(i).fixed()) {
            if (value != clues.cell(i).clue ||
                notes != 0)
                return false;

            continue;
        }

        if (value != 0) {
            if (next.setValue(i, value) !=
                EditResult::Changed)
                return false;
        } else if (notes != 0) {
            if (next.setNotes(i, notes) !=
                EditResult::Changed)
                return false;
        }
    }

    output = next;

    return true;
}

bool equalBoards(
    const Board& first,
    const Board& second
) noexcept {
    for (std::size_t i = 0; i < CellCount; ++i) {
        const auto& a = first.cells()[i];
        const auto& b = second.cells()[i];

        if (a.clue != b.clue
            || a.value != b.value
            || a.notes != b.notes) {
            return false;
        }
    }

    return true;
}

} // namespace

History::History(std::size_t limit)
    : limit_(limit) {

    if (limit_ == 0) {
        throw std::invalid_argument(
            "History limit must be positive"
        );
    }
}

bool History::load(std::string_view puzzle) {
    Board next;

    if (!next.load(puzzle)) {
        return false;
    }

    board_ = next;
    clearHistory();

    return true;
}

const Board& History::board() const noexcept {
    return board_;
}

void History::remember(const Board& previous) {
    undo_.push_back(previous);

    if (undo_.size() > limit_) {
        undo_.pop_front();
    }
}

EditResult History::commit(
    const Board& next,
    EditResult result
) {
    if (result != EditResult::Changed) {
        return result;
    }

    if (equalBoards(board_, next)) {
        return EditResult::Unchanged;
    }

    remember(board_);

    board_ = next;
    redo_.clear();

    return EditResult::Changed;
}

EditResult History::setValue(
    std::size_t index,
    int value,
    bool autoRemoveNotes
) {
    Board next = board_;

    const auto result =
        next.setValue(index, value);

    if (result == EditResult::Changed
        && value != 0
        && autoRemoveNotes) {
        removePeerNotes(next, index);
    }

    return commit(next, result);
}

EditResult History::clear(std::size_t index) {
    return setValue(index, 0);
}

EditResult History::setNotes(
    std::size_t index,
    unsigned int mask
) {
    Board next = board_;

    const auto result =
        next.setNotes(index, mask);

    return commit(next, result);
}

EditResult History::toggleNote(
    std::size_t index,
    int digit
) {
    Board next = board_;

    const auto result =
        next.toggleNote(index, digit);

    return commit(next, result);
}

EditResult History::clearNotes(
    std::size_t index
) {
    return setNotes(index, 0);
}

bool History::reset() {
    Board next = board_;

    next.reset();

    return commit(
        next,
        EditResult::Changed
    ) == EditResult::Changed;
}

bool History::undo() {
    if (undo_.empty()) {
        return false;
    }

    redo_.push_back(board_);

    board_ = undo_.back();
    undo_.pop_back();

    return true;
}

bool History::redo() {
    if (redo_.empty()) {
        return false;
    }

    remember(board_);

    board_ = redo_.back();
    redo_.pop_back();

    return true;
}

bool History::canUndo() const noexcept {
    return !undo_.empty();
}

bool History::canRedo() const noexcept {
    return !redo_.empty();
}

std::size_t History::undoCount() const noexcept {
    return undo_.size();
}

std::size_t History::redoCount() const noexcept {
    return redo_.size();
}

std::size_t History::limit() const noexcept {
    return limit_;
}

void History::clearHistory() noexcept {
    undo_.clear();
    redo_.clear();
}

HistorySnapshot History::snapshot() const
{
    HistorySnapshot result;

    result.clues = board_.cluesString();
    result.current = encodeBoard(board_);

    result.undo.reserve(undo_.size());
    result.redo.reserve(redo_.size());

    for (const auto& board : undo_)
        result.undo.push_back(encodeBoard(board));

    for (const auto& board : redo_)
        result.redo.push_back(encodeBoard(board));

    return result;
}

bool History::restore(
    const HistorySnapshot& state
)
{
    if (state.undo.size() > limit_ ||
        state.redo.size() >
            limit_ - state.undo.size())
        return false;

    Board clues;

    if (!clues.load(state.clues))
        return false;

    Board current;

    if (!decodeBoard(clues, state.current, current))
        return false;

    std::deque<Board> undo;
    std::deque<Board> redo;

    for (const auto& stored : state.undo) {
        Board board;

        if (!decodeBoard(clues, stored, board))
            return false;

        undo.push_back(board);
    }

    for (const auto& stored : state.redo) {
        Board board;

        if (!decodeBoard(clues, stored, board))
            return false;

        redo.push_back(board);
    }

    // Commit only after every snapshot has passed validation.
    board_ = current;

    undo_.swap(undo);
    redo_.swap(redo);

    return true;
}

} // namespace sudoku8020
