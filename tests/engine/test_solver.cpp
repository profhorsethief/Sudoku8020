// SPDX-License-Identifier: GPL-3.0-or-later

#include "board.hpp"
#include "solver.hpp"
#include "validation.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace sudoku8020;

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        ++passed;
        std::cout << "PASS: " << name << '\n';
    } else {
        ++failed;
        std::cerr << "FAIL: " << name << '\n';
    }
}

bool validSolution(
    const std::string& puzzle,
    const std::string& solution
) {
    Board board;

    if (puzzle.size() != CellCount
        || !board.load(solution)
        || !validate(board).solved()) {
        return false;
    }

    for (std::size_t i = 0; i < CellCount; ++i) {
        if (puzzle[i] != '0'
            && puzzle[i] != solution[i]) {
            return false;
        }
    }

    return true;
}

} // namespace

int main() {
    const std::string puzzle =
        "530070000"
        "600195000"
        "098000060"
        "800060003"
        "400803001"
        "700020006"
        "060000280"
        "000419005"
        "000080079";

    const std::string solution =
        "534678912"
        "672195348"
        "198342567"
        "859761423"
        "426853791"
        "713924856"
        "961537284"
        "287419635"
        "345286179";

    const Solver solver;

    auto result = solver.solve(puzzle);

    check(result.status == SolveStatus::Unique,
          "Recognize uniquely solvable puzzle");

    check(result.solutionCount == 1,
          "Unique puzzle returns one solution");

    check(result.hasSolution(),
          "Unique puzzle reports solution");

    check(result.unique(),
          "Unique result convenience method");

    check(result.solution == solution,
          "Match independently known solution");

    check(validSolution(puzzle, result.solution),
          "Solution satisfies clues and Sudoku rules");

    check(result.secondSolution.empty(),
          "Unique puzzle has no second solution");

    check(result.searchNodes > 0,
          "Solver records search activity");

    const auto firstSearchNodes = result.searchNodes;

    result = solver.solve(solution);

    check(result.status == SolveStatus::Unique,
          "Completed board has one solution");

    check(result.solution == solution,
          "Completed board returned unchanged");

    std::string oneBlank = solution;
    oneBlank[0] = '0';

    result = solver.solve(oneBlank);

    check(result.unique(),
          "One-blank puzzle is unique");

    check(result.solution == solution,
          "Correctly solve one remaining cell");

    result = solver.solve("123");

    check(result.status == SolveStatus::Invalid,
          "Reject short puzzle");

    check(result.solutionCount == 0,
          "Invalid puzzle has zero solutions");

    check(result.solution.empty(),
          "Invalid puzzle returns no solution data");

    check(!result.hasSolution(),
          "Invalid puzzle reports no solution");

    check(
        solver.solve(std::string(82, '0')).status
            == SolveStatus::Invalid,
        "Reject oversized puzzle"
    );

    check(
        solver.solve(std::string(81, 'x')).status
            == SolveStatus::Invalid,
        "Reject nonnumeric puzzle"
    );

    check(
        solver.solve(
            "55" + std::string(79, '0')
        ).status == SolveStatus::Invalid,
        "Reject contradictory row clues"
    );

    std::string columnConflict(81, '0');
    columnConflict[0] = '5';
    columnConflict[72] = '5';

    check(
        solver.solve(columnConflict).status
            == SolveStatus::Invalid,
        "Reject contradictory column clues"
    );

    std::string boxConflict(81, '0');
    boxConflict[0] = '5';
    boxConflict[10] = '5';

    check(
        solver.solve(boxConflict).status
            == SolveStatus::Invalid,
        "Reject contradictory box clues"
    );

    const std::string impossible =
        "012345678"
        "900000000"
        "000000000"
        "000000000"
        "000000000"
        "000000000"
        "000000000"
        "000000000"
        "000000000";

    Board board;
    board.load(impossible);

    check(validate(board).valid(),
          "Impossible fixture has no direct conflicts");

    result = solver.solve(impossible);

    check(result.status == SolveStatus::Unsolvable,
          "Recognize conflict-free impossible puzzle");

    check(result.solutionCount == 0,
          "Impossible puzzle has zero solutions");

    check(result.solution.empty(),
          "Impossible puzzle returns no solution");

    const std::string empty(81, '0');

    result = solver.solve(empty);

    check(result.status == SolveStatus::Multiple,
          "Recognize multiple-solution puzzle");

    check(result.solutionCount == 2,
          "Stop enumeration after second solution");

    check(result.hasSolution(),
          "Ambiguous puzzle has solutions");

    check(!result.unique(),
          "Ambiguous puzzle is not unique");

    check(result.solution != result.secondSolution,
          "Returned solutions are distinct");

    check(validSolution(empty, result.solution),
          "First ambiguous solution is valid");

    check(validSolution(empty, result.secondSolution),
          "Second ambiguous solution is valid");

    std::string ambiguous = solution;

    for (auto& digit : ambiguous) {
        if (digit == '1' || digit == '2') {
            digit = '0';
        }
    }

    result = solver.solve(ambiguous);

    check(result.status == SolveStatus::Multiple,
          "Detect ambiguity in partially filled puzzle");

    check(validSolution(ambiguous, result.solution),
          "Ambiguous solution preserves original clues");

    check(validSolution(
              ambiguous,
              result.secondSolution
          ),
          "Second solution preserves original clues");

    board.load(puzzle);
    board.setValue(2, 5);
    board.setNotes(3, AllNotes);

    const auto beforeValues = board.valuesString();
    const auto beforeClues = board.cluesString();
    const auto beforeNotes = board.cell(3).notes;

    result = solver.solve(board);

    check(result.unique(),
          "Default solver uses original clues");

    check(result.solution == solution,
          "Original-clue solver ignores player errors");

    result = solver.solve(
        board,
        ValueSource::CurrentValues
    );

    check(result.status == SolveStatus::Invalid,
          "Current-value solver detects player conflict");

    check(board.valuesString() == beforeValues,
          "Solver preserves current player values");

    check(board.cluesString() == beforeClues,
          "Solver preserves original clues");

    check(board.cell(3).notes == beforeNotes,
          "Solver preserves pencil marks");

    board.setValue(2, 4);

    result = solver.solve(
        board,
        ValueSource::CurrentValues
    );

    check(result.unique(),
          "Correct player entry remains solvable");

    check(result.solution == solution,
          "Current-value solver returns correct solution");

    board.setValue(2, 1);

    check(validate(board).valid(),
          "Incorrect player entry can be conflict-free");

    result = solver.solve(
        board,
        ValueSource::CurrentValues
    );

    check(result.status == SolveStatus::Unsolvable,
          "Detect logically impossible player entry");

    check(solver.solve(board).unique(),
          "Original puzzle remains uniquely solvable");

    bool reusable = true;

    for (int i = 0; i < 100; ++i) {
        const auto unique = solver.solve(puzzle);
        const auto multiple = solver.solve(empty);
        const auto none = solver.solve(impossible);
        const auto invalid = solver.solve("x");

        reusable &=
            unique.unique()
            && unique.solution == solution
            && unique.searchNodes == firstSearchNodes
            && multiple.solutionCount == 2
            && none.status == SolveStatus::Unsolvable
            && invalid.status == SolveStatus::Invalid;
    }

    check(reusable,
          "400 repeated mixed solver calls are independent");

    const auto repeated = solver.solve(puzzle);

    check(repeated.solution == solution,
          "Solver remains reusable after mixed workload");

    std::cout
        << "\n=== SOLVER TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n'
        << "Reference puzzle search nodes: "
        << firstSearchNodes << '\n';

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
