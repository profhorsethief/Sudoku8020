// SPDX-License-Identifier: GPL-3.0-or-later

#include "solver.hpp"

#include <array>
#include <cstddef>
#include <stdexcept>

namespace sudoku8020 {

namespace {

constexpr int ConstraintCount = 324;
constexpr int AssignmentCount = 729;

constexpr int MaxNodes =
    1 + ConstraintCount + AssignmentCount * 4;

constexpr int Root = 0;
constexpr int SolutionLimit = 2;

struct Node {
    int left = 0;
    int right = 0;
    int up = 0;
    int down = 0;
    int column = 0;
    int assignment = -1;
};

class ExactCover {
public:
    explicit ExactCover(
        const std::string& puzzle
    ) {
        initialize();

        for (int row = 0; row < 9; ++row) {
            for (int col = 0; col < 9; ++col) {
                const int index = row * 9 + col;

                const int given =
                    puzzle[index] - '0';

                for (int digit = 0;
                     digit < 9;
                     ++digit) {

                    if (given != 0
                        && given != digit + 1) {
                        continue;
                    }

                    addAssignment(
                        row,
                        col,
                        digit
                    );
                }
            }
        }
    }

    SolveResult run() {
        search(0);

        if (result_.solutionCount == 0) {
            result_.status =
                SolveStatus::Unsolvable;
        } else if (result_.solutionCount == 1) {
            result_.status =
                SolveStatus::Unique;
        } else {
            result_.status =
                SolveStatus::Multiple;
        }

        return result_;
    }

private:
    std::array<Node, MaxNodes> nodes_{};

    std::array<int, ConstraintCount + 1>
        sizes_{};

    std::array<int, CellCount> selected_{};

    int nextNode_ = ConstraintCount + 1;

    SolveResult result_{};

    void initialize() {
        nodes_[Root].left = ConstraintCount;
        nodes_[Root].right = 1;

        for (int col = 1;
             col <= ConstraintCount;
             ++col) {

            auto& node = nodes_[col];

            node.left = col - 1;

            node.right =
                col == ConstraintCount
                    ? Root
                    : col + 1;

            node.up = col;
            node.down = col;
            node.column = col;

            sizes_[col] = 0;
        }
    }

    void addAssignment(
        int row,
        int col,
        int digit
    ) {
        const int cell = row * 9 + col;

        const int box =
            (row / 3) * 3 + col / 3;

        const int assignment =
            cell * 9 + digit;

        const std::array<int, 4> columns{
            1 + cell,
            82 + row * 9 + digit,
            163 + col * 9 + digit,
            244 + box * 9 + digit
        };

        int first = -1;
        int previous = -1;

        for (const int column : columns) {
            if (nextNode_ >= MaxNodes) {
                throw std::logic_error(
                    "Exact-cover node capacity exceeded"
                );
            }

            const int index = nextNode_++;

            auto& node = nodes_[index];

            node.column = column;
            node.assignment = assignment;

            node.up = nodes_[column].up;
            node.down = column;

            nodes_[node.up].down = index;
            nodes_[column].up = index;

            ++sizes_[column];

            if (first == -1) {
                first = index;
                node.left = index;
                node.right = index;
            } else {
                node.left = previous;
                node.right = first;

                nodes_[previous].right = index;
                nodes_[first].left = index;
            }

            previous = index;
        }
    }

    void cover(int column) {
        nodes_[nodes_[column].right].left =
            nodes_[column].left;

        nodes_[nodes_[column].left].right =
            nodes_[column].right;

        for (int row = nodes_[column].down;
             row != column;
             row = nodes_[row].down) {

            for (int node = nodes_[row].right;
                 node != row;
                 node = nodes_[node].right) {

                nodes_[nodes_[node].down].up =
                    nodes_[node].up;

                nodes_[nodes_[node].up].down =
                    nodes_[node].down;

                --sizes_[nodes_[node].column];
            }
        }
    }

    void uncover(int column) {
        for (int row = nodes_[column].up;
             row != column;
             row = nodes_[row].up) {

            for (int node = nodes_[row].left;
                 node != row;
                 node = nodes_[node].left) {

                ++sizes_[nodes_[node].column];

                nodes_[nodes_[node].down].up =
                    node;

                nodes_[nodes_[node].up].down =
                    node;
            }
        }

        nodes_[nodes_[column].right].left =
            column;

        nodes_[nodes_[column].left].right =
            column;
    }

    int chooseColumn() const {
        int best = nodes_[Root].right;

        for (int col = best;
             col != Root;
             col = nodes_[col].right) {

            if (sizes_[col] < sizes_[best]) {
                best = col;
            }

            if (sizes_[best] == 0) {
                break;
            }
        }

        return best;
    }

    void recordSolution(int depth) {
        if (depth != static_cast<int>(CellCount)) {
            throw std::logic_error(
                "Incomplete exact-cover solution"
            );
        }

        std::string solution(CellCount, '0');

        for (int i = 0; i < depth; ++i) {
            const int assignment = selected_[i];

            const int cell = assignment / 9;

            const int digit =
                assignment % 9 + 1;

            solution[cell] =
                static_cast<char>('0' + digit);
        }

        if (result_.solutionCount == 0) {
            result_.solution = solution;
        } else {
            result_.secondSolution = solution;
        }

        ++result_.solutionCount;
    }

    void search(int depth) {
        ++result_.searchNodes;

        if (nodes_[Root].right == Root) {
            recordSolution(depth);
            return;
        }

        if (depth >= static_cast<int>(CellCount)) {
            throw std::logic_error(
                "Exact-cover depth exceeded"
            );
        }

        const int column = chooseColumn();

        if (sizes_[column] == 0) {
            return;
        }

        cover(column);

        for (int row = nodes_[column].down;
             row != column;
             row = nodes_[row].down) {

            selected_[depth] =
                nodes_[row].assignment;

            for (int node = nodes_[row].right;
                 node != row;
                 node = nodes_[node].right) {

                cover(nodes_[node].column);
            }

            search(depth + 1);

            for (int node = nodes_[row].left;
                 node != row;
                 node = nodes_[node].left) {

                uncover(nodes_[node].column);
            }

            if (result_.solutionCount
                >= SolutionLimit) {
                break;
            }
        }

        uncover(column);
    }
};

} // namespace

SolveResult Solver::solve(
    std::string_view puzzle
) const {
    Board board;

    if (!board.load(puzzle)) {
        return {};
    }

    if (!validate(board).valid()) {
        return {};
    }

    ExactCover matrix(board.cluesString());

    return matrix.run();
}

SolveResult Solver::solve(
    const Board& board,
    ValueSource source
) const {
    if (source == ValueSource::OriginalClues) {
        return solve(board.cluesString());
    }

    return solve(board.valuesString());
}

} // namespace sudoku8020
