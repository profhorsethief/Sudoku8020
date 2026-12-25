// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "history.hpp"
#include "solver.hpp"
#include "validation.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace sudoku8020 {

enum class InputMode {
    Number,
    Pencil
};

enum class Direction {
    Up,
    Down,
    Left,
    Right
};

enum class GameStatus {
    NoPuzzle,
    Playing,
    Completed
};

enum class ActionResult {
    Applied,
    Unchanged,
    Rejected,
    NoPuzzle,
    Completed
};

struct GameSnapshot {
    HistorySnapshot history;

    std::size_t selected = 0;

    InputMode mode = InputMode::Number;

    bool autoRemoveNotes = false;
};

class Game {
public:
    explicit Game(
        std::size_t historyLimit =
            History::DefaultLimit
    );

    SolveStatus load(std::string_view puzzle);

    const Board& board() const noexcept;

    GameStatus status() const;

    bool active() const noexcept;

    std::size_t selected() const noexcept;

    bool select(std::size_t index);

    bool move(Direction direction);

    InputMode mode() const noexcept;

    void setMode(InputMode mode) noexcept;

    void toggleMode() noexcept;

    bool autoRemoveNotes() const noexcept;

    void setAutoRemoveNotes(bool enabled) noexcept;

    ActionResult enterDigit(int digit);

    ActionResult clearSelected();

    ActionResult hint();

    bool selectedValueCorrect() const;

    bool undo();
    bool redo();
    bool reset();

    bool canUndo() const noexcept;
    bool canRedo() const noexcept;

    std::size_t undoCount() const noexcept;
    std::size_t redoCount() const noexcept;

    std::optional<GameSnapshot> snapshot() const;

    bool restore(
        const GameSnapshot& state
    );

private:
    History history_;
    Solver solver_;

    std::string solution_;

    bool active_ = false;

    std::size_t selected_ = 0;

    InputMode mode_ = InputMode::Number;

    bool autoRemoveNotes_ = false;

    static ActionResult translate(
        EditResult result
    ) noexcept;
};

} // namespace sudoku8020
