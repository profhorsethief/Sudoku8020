// SPDX-License-Identifier: GPL-3.0-or-later

#include "board.hpp"
#include "solver.hpp"
#include "validation.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace sudoku8020;

namespace {

struct Statistics {
    std::size_t passed = 0;
    std::size_t failed = 0;

    std::vector<double> times;

    std::uint64_t totalNodes = 0;
    std::uint64_t maxNodes = 0;
};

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

double percentile(
    const std::vector<double>& sorted,
    double fraction
) {
    if (sorted.empty()) {
        return 0;
    }

    const auto index =
        static_cast<std::size_t>(
            std::ceil(fraction * sorted.size())
        ) - 1;

    return sorted[index];
}

void printStatistics(
    const std::string& name,
    Statistics stats
) {
    std::sort(
        stats.times.begin(),
        stats.times.end()
    );

    const double total = std::accumulate(
        stats.times.begin(),
        stats.times.end(),
        0.0
    );

    const double average =
        stats.times.empty()
            ? 0
            : total / stats.times.size();

    const double maximum =
        stats.times.empty()
            ? 0
            : stats.times.back();

    std::cout
        << "\n" << name << '\n'
        << "  Passed: " << stats.passed << '\n'
        << "  Failed: " << stats.failed << '\n'
        << std::fixed << std::setprecision(3)
        << "  Average: " << average << " ms\n"
        << "  Median: "
        << percentile(stats.times, 0.50)
        << " ms\n"
        << "  P95: "
        << percentile(stats.times, 0.95)
        << " ms\n"
        << "  Maximum: " << maximum << " ms\n"
        << "  Total: " << total << " ms\n"
        << "  Total search nodes: "
        << stats.totalNodes << '\n'
        << "  Maximum search nodes: "
        << stats.maxNodes << '\n';
}

void record(
    Statistics& stats,
    bool passed,
    double elapsed,
    std::uint64_t nodes
) {
    if (passed) {
        ++stats.passed;
    } else {
        ++stats.failed;
    }

    stats.times.push_back(elapsed);
    stats.totalNodes += nodes;

    stats.maxNodes = std::max(
        stats.maxNodes,
        nodes
    );
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr
            << "Usage: test_solver_library FIXTURES\n";

        return EXIT_FAILURE;
    }

    std::ifstream input(argv[1]);

    if (!input) {
        std::cerr << "Cannot open fixtures\n";
        return EXIT_FAILURE;
    }

    const Solver solver;

    Statistics overall;

    std::map<std::string, Statistics> groups;

    std::set<std::string> identifiers;
    std::set<std::string> puzzles;

    std::size_t total = 0;
    std::size_t exactMatches = 0;
    std::size_t uniqueResults = 0;
    std::size_t validSolutions = 0;
    std::size_t deterministicResults = 0;

    std::string slowestId;
    double slowestTime = 0;

    std::string line;

    while (std::getline(input, line)) {
        const auto fields = split(line);

        if (fields.size() != 5) {
            std::cerr << "Malformed fixture record\n";
            return EXIT_FAILURE;
        }

        const auto& id = fields[0];
        const auto& collection = fields[1];
        const auto& difficulty = fields[2];
        const auto& puzzle = fields[3];
        const auto& expected = fields[4];

        if (!identifiers.insert(id).second
            || !puzzles.insert(puzzle).second) {
            std::cerr
                << "Duplicate fixture: "
                << id << '\n';

            return EXIT_FAILURE;
        }

        ++total;

        const auto start =
            std::chrono::steady_clock::now();

        const auto result = solver.solve(puzzle);

        const auto finish =
            std::chrono::steady_clock::now();

        const double elapsed =
            std::chrono::duration<
                double,
                std::milli
            >(finish - start).count();

        const auto repeated =
            solver.solve(puzzle);

        const bool unique =
            result.status == SolveStatus::Unique
            && result.solutionCount == 1
            && result.secondSolution.empty();

        const bool exact =
            result.solution == expected;

        const bool valid =
            validSolution(
                puzzle,
                result.solution
            );

        const bool deterministic =
            repeated.status == result.status
            && repeated.solutionCount
                == result.solutionCount
            && repeated.solution == result.solution
            && repeated.secondSolution
                == result.secondSolution
            && repeated.searchNodes
                == result.searchNodes;

        uniqueResults += unique;
        exactMatches += exact;
        validSolutions += valid;
        deterministicResults += deterministic;

        const bool passed =
            unique
            && exact
            && valid
            && deterministic;

        record(
            overall,
            passed,
            elapsed,
            result.searchNodes
        );

        record(
            groups[collection + "/" + difficulty],
            passed,
            elapsed,
            result.searchNodes
        );

        if (elapsed > slowestTime) {
            slowestTime = elapsed;
            slowestId = id;
        }

        if (!passed) {
            std::cerr
                << "FAIL: " << id
                << " unique=" << unique
                << " exact=" << exact
                << " valid=" << valid
                << " deterministic=" << deterministic
                << '\n';
        }

        if (total % 25 == 0 || total == 290) {
            std::cout
                << "Validated "
                << total << "/290\n";
        }
    }

    std::cout
        << "\n=== DIFFICULTY GROUP STATISTICS ===\n";

    for (const auto& entry : groups) {
        printStatistics(
            entry.first,
            entry.second
        );
    }

    std::cout
        << "\n=== OVERALL SOLVER PERFORMANCE ===\n";

    printStatistics("Complete library", overall);

    std::cout
        << "Slowest puzzle: " << slowestId << '\n';

    std::cout
        << "\n=== CROSS-ALGORITHM VERIFICATION ===\n"
        << "Total puzzle records: " << total << '\n'
        << "Distinct puzzle records: "
        << puzzles.size() << '\n'
        << "Unique solutions: "
        << uniqueResults << '\n'
        << "Exact Python/C++ matches: "
        << exactMatches << '\n'
        << "Valid completed solutions: "
        << validSolutions << '\n'
        << "Deterministic repeated results: "
        << deterministicResults << '\n'
        << "Total solver invocations: "
        << total * 2 << '\n'
        << "Failed puzzles: "
        << overall.failed << '\n';

    const std::map<std::string, std::size_t>
        expectedGroups{
            {"classic/easy", 30},
            {"classic/medium", 30},
            {"classic/hard", 30},
            {"starter/basic", 50},
            {"starter/intermediate", 50},
            {"starter/advanced", 50},
            {"starter/master", 50}
        };

    bool groupsValid =
        groups.size() == expectedGroups.size();

    for (const auto& entry : expectedGroups) {
        const auto found = groups.find(entry.first);

        if (found == groups.end()
            || found->second.passed != entry.second
            || found->second.failed != 0) {
            groupsValid = false;
        }
    }

    if (total != 290
        || overall.failed != 0
        || exactMatches != 290
        || uniqueResults != 290
        || validSolutions != 290
        || deterministicResults != 290
        || !groupsValid) {

        std::cerr
            << "Full-library solver regression: FAIL\n";

        return EXIT_FAILURE;
    }

    std::cout
        << "Difficulty group coverage: PASS\n"
        << "Full-library solver regression: PASS\n";

    return EXIT_SUCCESS;
}
