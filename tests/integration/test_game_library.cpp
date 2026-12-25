// SPDX-License-Identifier: GPL-3.0-or-later

#include "game.hpp"
#include "candidates.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace sudoku8020;

namespace {

std::size_t checks = 0;
std::size_t entries = 0;
std::size_t undos = 0;
std::size_t redos = 0;
std::size_t hints = 0;

void require(
    bool condition,
    const std::string& message
) {
    ++checks;

    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool sameBoard(
    const Board& a,
    const Board& b
) {
    for (std::size_t i = 0; i < CellCount; ++i) {
        const auto& x = a.cell(i);
        const auto& y = b.cell(i);

        if (x.clue != y.clue
            || x.value != y.value
            || x.notes != y.notes) {
            return false;
        }
    }

    return true;
}

std::vector<std::string> split(
    const std::string& line
) {
    std::vector<std::string> fields;

    std::istringstream input(line);

    std::string field;

    while (std::getline(input, field, '\t')) {
        fields.push_back(field);
    }

    return fields;
}

void exercise(
    Game& game,
    const std::string& puzzle,
    const std::string& solution,
    bool automaticNotes
) {
    require(
        game.load(puzzle) == SolveStatus::Unique,
        "Puzzle must load uniquely"
    );

    require(
        game.status() == GameStatus::Playing,
        "Initial game must be playing"
    );

    require(
        game.board().cluesString() == puzzle,
        "Original clues must match fixture"
    );

    require(
        !game.canUndo() && !game.canRedo(),
        "New puzzle must have empty history"
    );

    game.setAutoRemoveNotes(automaticNotes);

    const Board initial = game.board();

    const auto selected = game.selected();

    require(
        !game.board().cell(selected).fixed(),
        "Initial selection must be editable"
    );

    const int correct =
        solution[selected] - '0';

    game.setMode(InputMode::Pencil);

    require(
        game.enterDigit(correct)
            == ActionResult::Applied,
        "Pencil entry must succeed"
    );

    require(
        containsDigit(
            game.board().cell(selected).notes,
            correct
        ),
        "Pencil mark must be stored"
    );

    const Board beforeHint = game.board();

    require(
        game.hint() == ActionResult::Applied,
        "Hint must succeed"
    );

    ++hints;

    require(
        game.selectedValueCorrect(),
        "Hint must match verified solution"
    );

    require(
        game.undo(),
        "Hint undo must succeed"
    );

    ++undos;

    require(
        sameBoard(game.board(), beforeHint),
        "Hint undo must restore pencil marks"
    );

    require(
        game.redo(),
        "Hint redo must succeed"
    );

    ++redos;

    require(
        game.selectedValueCorrect(),
        "Hint redo must restore correct value"
    );

    require(
        game.undo(),
        "Second hint undo must succeed"
    );

    ++undos;

    require(
        game.undo(),
        "Pencil entry undo must succeed"
    );

    ++undos;

    require(
        sameBoard(game.board(), initial),
        "Pre-game board must be restored"
    );

    require(
        !game.canUndo(),
        "Initial undo history must be exhausted"
    );

    game.setMode(InputMode::Number);

    std::vector<Board> snapshots;

    snapshots.push_back(game.board());

    for (std::size_t i = 0; i < CellCount; ++i) {
        if (game.board().cell(i).fixed()) {
            continue;
        }

        game.select(i);

        require(
            game.enterDigit(solution[i] - '0')
                == ActionResult::Applied,
            "Correct digit entry must succeed"
        );

        ++entries;

        require(
            game.selectedValueCorrect(),
            "Entered digit must be correct"
        );

        require(
            validate(game.board()).valid(),
            "Correct entries must remain conflict-free"
        );

        snapshots.push_back(game.board());
    }

    require(
        game.status() == GameStatus::Completed,
        "Puzzle must complete"
    );

    require(
        game.board().valuesString() == solution,
        "Completed board must match Python solution"
    );

    require(
        game.undoCount() == snapshots.size() - 1,
        "History must contain all player moves"
    );

    require(
        !game.canRedo(),
        "New entries must discard obsolete redo"
    );

    require(
        game.clearSelected() == ActionResult::Completed,
        "Completed puzzle must reject clearing"
    );

    for (std::size_t i = snapshots.size() - 1;
         i > 0;
         --i) {

        require(
            game.undo(),
            "Gameplay undo must succeed"
        );

        ++undos;

        require(
            sameBoard(game.board(), snapshots[i - 1]),
            "Undo snapshot must match exactly"
        );

        require(
            game.status() == GameStatus::Playing,
            "Undo must reopen completed game"
        );
    }

    require(
        !game.canUndo(),
        "All gameplay undo operations exhausted"
    );

    require(
        sameBoard(game.board(), initial),
        "All undo operations must restore initial board"
    );

    for (std::size_t i = 1;
         i < snapshots.size();
         ++i) {

        require(
            game.redo(),
            "Gameplay redo must succeed"
        );

        ++redos;

        require(
            sameBoard(game.board(), snapshots[i]),
            "Redo snapshot must match exactly"
        );

        const auto expectedStatus =
            i + 1 == snapshots.size()
                ? GameStatus::Completed
                : GameStatus::Playing;

        require(
            game.status() == expectedStatus,
            "Redo must restore correct game status"
        );
    }

    require(
        !game.canRedo(),
        "All gameplay redo operations exhausted"
    );

    require(
        game.status() == GameStatus::Completed,
        "Redo must restore completion"
    );

    require(
        game.reset(),
        "Completed game reset must succeed"
    );

    require(
        sameBoard(game.board(), initial),
        "Reset must restore all original cells"
    );

    require(
        game.status() == GameStatus::Playing,
        "Reset must reopen game"
    );

    require(
        game.undo(),
        "Reset must be reversible"
    );

    ++undos;

    require(
        game.status() == GameStatus::Completed,
        "Undo reset must restore completion"
    );

    require(
        game.board().valuesString() == solution,
        "Undo reset must restore exact solution"
    );

    require(
        game.redo(),
        "Reset redo must succeed"
    );

    ++redos;

    require(
        sameBoard(game.board(), initial),
        "Reset redo must restore original board"
    );
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr
            << "Usage: test_game_library FIXTURES\n";

        return EXIT_FAILURE;
    }

    std::ifstream input(argv[1]);

    if (!input) {
        std::cerr << "Cannot open fixtures\n";
        return EXIT_FAILURE;
    }

    Game game;

    std::size_t passed = 0;
    std::size_t failed = 0;
    std::size_t autoEnabled = 0;
    std::size_t autoDisabled = 0;

    std::set<std::string> identifiers;
    std::set<std::string> puzzles;

    std::string line;

    while (std::getline(input, line)) {
        const auto fields = split(line);

        if (fields.size() != 5) {
            std::cerr << "Malformed fixture\n";
            return EXIT_FAILURE;
        }

        const auto& id = fields[0];
        const auto& puzzle = fields[3];
        const auto& solution = fields[4];

        if (!identifiers.insert(id).second
            || !puzzles.insert(puzzle).second
            || puzzle.size() != CellCount
            || solution.size() != CellCount) {
            std::cerr << "Invalid fixture: " << id << '\n';
            return EXIT_FAILURE;
        }

        const bool automaticNotes =
            identifiers.size() % 2 == 0;

        try {
            exercise(
                game,
                puzzle,
                solution,
                automaticNotes
            );

            ++passed;

            if (automaticNotes) {
                ++autoEnabled;
            } else {
                ++autoDisabled;
            }

        } catch (const std::exception& error) {
            ++failed;

            std::cerr
                << "FAIL: " << id
                << ": " << error.what()
                << '\n';
        }

        const auto total = passed + failed;

        if (total % 25 == 0 || total == 290) {
            std::cout
                << "Gameplay sessions verified: "
                << total << "/290\n";
        }
    }

    std::cout
        << "\n=== FULL GAMEPLAY REGRESSION SUMMARY ===\n"
        << "Passed puzzles: " << passed << '\n'
        << "Failed puzzles: " << failed << '\n'
        << "Distinct puzzles: " << puzzles.size() << '\n'
        << "Automatic notes enabled: "
        << autoEnabled << '\n'
        << "Automatic notes disabled: "
        << autoDisabled << '\n'
        << "Individual assertions: " << checks << '\n'
        << "Correct digit entries: " << entries << '\n'
        << "Undo operations: " << undos << '\n'
        << "Redo operations: " << redos << '\n'
        << "Hints exercised: " << hints << '\n';

    if (passed != 290
        || failed != 0
        || autoEnabled != 145
        || autoDisabled != 145) {

        std::cerr << "Gameplay regression: FAIL\n";

        return EXIT_FAILURE;
    }

    std::cout << "Gameplay regression: PASS\n";

    return EXIT_SUCCESS;
}
