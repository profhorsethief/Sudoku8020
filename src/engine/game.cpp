// SPDX-License-Identifier: GPL-3.0-or-later

#include "game.hpp"

#include <utility>

namespace sudoku8020 {

Game::Game(std::size_t historyLimit)
    : history_(historyLimit) {
}

SolveStatus Game::load(std::string_view puzzle) {
    auto result = solver_.solve(puzzle);

    if (result.status != SolveStatus::Unique) {
        return result.status;
    }

    if (!history_.load(puzzle)) {
        return SolveStatus::Invalid;
    }

    solution_ = std::move(result.solution);

    active_ = true;
    selected_ = 0;
    mode_ = InputMode::Number;

    // Initially select the first editable cell.
    for (std::size_t i = 0; i < CellCount; ++i) {
        if (!board().cell(i).fixed()) {
            selected_ = i;
            break;
        }
    }

    return SolveStatus::Unique;
}

const Board& Game::board() const noexcept {
    return history_.board();
}

GameStatus Game::status() const {
    if (!active_) {
        return GameStatus::NoPuzzle;
    }

    return validate(board()).solved()
        ? GameStatus::Completed
        : GameStatus::Playing;
}

bool Game::active() const noexcept {
    return active_;
}

std::size_t Game::selected() const noexcept {
    return selected_;
}

bool Game::select(std::size_t index) {
    if (!active_
        || index >= CellCount
        || index == selected_) {
        return false;
    }

    selected_ = index;

    return true;
}

bool Game::move(Direction direction) {
    if (!active_) {
        return false;
    }

    const auto row = selected_ / 9;
    const auto col = selected_ % 9;

    switch (direction) {
    case Direction::Up:
        return row > 0
            && select(selected_ - 9);

    case Direction::Down:
        return row < 8
            && select(selected_ + 9);

    case Direction::Left:
        return col > 0
            && select(selected_ - 1);

    case Direction::Right:
        return col < 8
            && select(selected_ + 1);
    }

    return false;
}

InputMode Game::mode() const noexcept {
    return mode_;
}

void Game::setMode(InputMode mode) noexcept {
    mode_ = mode;
}

void Game::toggleMode() noexcept {
    mode_ = mode_ == InputMode::Number
        ? InputMode::Pencil
        : InputMode::Number;
}

bool Game::autoRemoveNotes() const noexcept {
    return autoRemoveNotes_;
}

void Game::setAutoRemoveNotes(
    bool enabled
) noexcept {
    autoRemoveNotes_ = enabled;
}

ActionResult Game::translate(
    EditResult result
) noexcept {
    if (result == EditResult::Changed) {
        return ActionResult::Applied;
    }

    if (result == EditResult::Unchanged) {
        return ActionResult::Unchanged;
    }

    return ActionResult::Rejected;
}

ActionResult Game::enterDigit(int digit) {
    if (!active_) {
        return ActionResult::NoPuzzle;
    }

    if (status() == GameStatus::Completed) {
        return ActionResult::Completed;
    }

    if (digit < 0 || digit > 9) {
        return ActionResult::Rejected;
    }

    if (digit == 0) {
        return clearSelected();
    }

    if (mode_ == InputMode::Pencil) {
        return translate(
            history_.toggleNote(selected_, digit)
        );
    }

    return translate(
        history_.setValue(
            selected_,
            digit,
            autoRemoveNotes_
        )
    );
}

ActionResult Game::clearSelected() {
    if (!active_) {
        return ActionResult::NoPuzzle;
    }

    if (status() == GameStatus::Completed) {
        return ActionResult::Completed;
    }

    return translate(
        history_.clear(selected_)
    );
}

ActionResult Game::hint() {
    if (!active_) {
        return ActionResult::NoPuzzle;
    }

    if (status() == GameStatus::Completed) {
        return ActionResult::Completed;
    }

    if (board().cell(selected_).fixed()) {
        return ActionResult::Rejected;
    }

    const int digit =
        solution_[selected_] - '0';

    return translate(
        history_.setValue(
            selected_,
            digit,
            autoRemoveNotes_
        )
    );
}

bool Game::selectedValueCorrect() const {
    if (!active_) {
        return false;
    }

    const auto value =
        board().cell(selected_).value;

    return value != 0
        && value == solution_[selected_] - '0';
}

bool Game::undo() {
    return active_ && history_.undo();
}

bool Game::redo() {
    return active_ && history_.redo();
}

bool Game::reset() {
    if (!active_) {
        return false;
    }

    return history_.reset();
}

bool Game::canUndo() const noexcept {
    return active_ && history_.canUndo();
}

bool Game::canRedo() const noexcept {
    return active_ && history_.canRedo();
}

std::size_t Game::undoCount() const noexcept {
    return history_.undoCount();
}

std::size_t Game::redoCount() const noexcept {
    return history_.redoCount();
}

std::optional<GameSnapshot> Game::snapshot() const
{
    if (!active_)
        return std::nullopt;

    GameSnapshot state;

    state.history = history_.snapshot();
    state.selected = selected_;
    state.mode = mode_;
    state.autoRemoveNotes = autoRemoveNotes_;

    return state;
}

bool Game::restore(
    const GameSnapshot& state
)
{
    if (state.selected >= CellCount)
        return false;

    if (state.mode != InputMode::Number &&
        state.mode != InputMode::Pencil)
        return false;

    History next(history_.limit());

    if (!next.restore(state.history))
        return false;

    // Recompute the original puzzle solution rather
    // than trusting a solution stored in a save file.
    auto result = solver_.solve(state.history.clues);

    if (result.status != SolveStatus::Unique)
        return false;

    history_ = std::move(next);
    solution_ = std::move(result.solution);

    selected_ = state.selected;
    mode_ = state.mode;
    autoRemoveNotes_ = state.autoRemoveNotes;

    active_ = true;

    return true;
}

} // namespace sudoku8020
