// SPDX-License-Identifier: GPL-3.0-or-later

#include "puzzle_selector.hpp"

#include <array>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace sudoku8020;

namespace {

std::size_t checks = 0;

void require(bool condition, const char* message)
{
    ++checks;

    if (!condition) {
        throw std::runtime_error(message);
    }
}

template<typename Function>
void expectInvalid(Function function)
{
    bool rejected = false;

    try {
        function();
    } catch (const std::invalid_argument&) {
        rejected = true;
    }

    require(rejected, "Invalid input not rejected");
}

std::vector<PuzzleRecord> loadFixture(
    const char* path
) {
    std::ifstream input(path);

    require(
        static_cast<bool>(input),
        "Cannot open fixture"
    );

    std::vector<PuzzleRecord> records;

    std::string id;
    std::string level;
    std::string puzzle;

    while (input >> id >> level >> puzzle) {
        Difficulty difficulty;

        if (level == "easy") {
            difficulty = Difficulty::Easy;
        } else if (level == "medium") {
            difficulty = Difficulty::Medium;
        } else if (level == "hard") {
            difficulty = Difficulty::Hard;
        } else if (level == "expert") {
            difficulty = Difficulty::Expert;
        } else {
            throw std::runtime_error(
                "Unknown fixture difficulty"
            );
        }

        records.push_back({
            id, difficulty, puzzle
        });
    }

    require(
        input.eof(),
        "Malformed fixture"
    );

    return records;
}

} // namespace

int main(int argc, char** argv)
{
    try {
        require(argc == 2, "Fixture required");

        const auto records = loadFixture(argv[1]);

        const std::array<Difficulty, 4> levels = {
            Difficulty::Easy,
            Difficulty::Medium,
            Difficulty::Hard,
            Difficulty::Expert
        };

        const std::array<std::size_t, 4> counts = {
            80, 80, 80, 50
        };

        const std::array<const char*, 4> names = {
            "Easy", "Medium", "Hard", "Expert"
        };

        PuzzleSelector selector(records, 8020);

        require(
            selector.size() == 290,
            "Catalog size mismatch"
        );

        for (const auto& record : records) {
            const auto found =
                selector.find(record.id);

            require(
                found.has_value(),
                "Puzzle lookup failed"
            );

            require(
                found->puzzle == record.puzzle,
                "Lookup board mismatch"
            );

            require(
                found->difficulty ==
                    record.difficulty,
                "Lookup difficulty mismatch"
            );
        }

        require(
            !selector.find("nonexistent-puzzle"),
            "Unknown ID accepted"
        );

        std::cout
            << "Stable puzzle lookup: 290/290 PASS\n";

        std::size_t selections = 0;

        for (std::size_t level = 0;
             level < levels.size(); ++level) {

            const auto difficulty = levels[level];
            const auto count = counts[level];

            require(
                selector.count(difficulty) == count,
                "Difficulty count mismatch"
            );

            std::string previous;

            for (int cycle = 0;
                 cycle < 100; ++cycle) {

                std::set<std::string> seen;

                for (std::size_t i = 0;
                     i < count; ++i) {

                    const auto record =
                        selector.next(difficulty);

                    require(
                        record.has_value(),
                        "Missing puzzle"
                    );

                    require(
                        record->difficulty ==
                            difficulty,
                        "Wrong difficulty"
                    );

                    require(
                        record->id != previous,
                        "Consecutive repetition"
                    );

                    require(
                        seen.insert(record->id).second,
                        "Repeated puzzle within cycle"
                    );

                    require(
                        selector.remaining(difficulty)
                            == count - i - 1,
                        "Incorrect remaining count"
                    );

                    previous = record->id;
                    ++selections;
                }

                require(
                    seen.size() == count,
                    "Incomplete selection cycle"
                );
            }

            std::cout
                << names[level]
                << ": 100 complete cycles, "
                << count * 100
                << " selections: PASS\n";
        }

        PuzzleSelector mixed(records, 12345);

        std::array<std::set<std::string>, 4> seen;

        for (std::size_t round = 0;
             round < 80; ++round) {

            for (std::size_t level = 0;
                 level < levels.size(); ++level) {

                if (round >= counts[level]) {
                    continue;
                }

                const auto record =
                    mixed.next(levels[level]);

                require(
                    record.has_value(),
                    "Missing interleaved puzzle"
                );

                require(
                    seen[level].insert(
                        record->id
                    ).second,
                    "Interleaved queue repetition"
                );

                require(
                    mixed.remaining(levels[level])
                        == counts[level] - round - 1,
                    "Interleaved remaining mismatch"
                );
            }
        }

        std::cout
            << "Independent difficulty queues: PASS\n";

        PuzzleSelector first(records, 8020);
        PuzzleSelector second(records, 8020);

        for (int i = 0; i < 1000; ++i) {
            const auto difficulty =
                levels[i % levels.size()];

            const auto a = first.next(difficulty);
            const auto b = second.next(difficulty);

            require(
                a && b && a->id == b->id,
                "Seed reproducibility failure"
            );
        }

        std::cout
            << "Seed reproducibility: PASS\n";

        PuzzleSelector empty({}, 1);

        require(
            !empty.next(Difficulty::Easy),
            "Empty queue returned puzzle"
        );

        require(
            empty.count(Difficulty::Easy) == 0,
            "Empty queue count mismatch"
        );

        PuzzleSelector single({records.front()}, 1);

        for (int i = 0; i < 10; ++i) {
            const auto result =
                single.next(records.front().difficulty);

            require(
                result &&
                    result->id == records.front().id,
                "Single-member queue failure"
            );
        }

        std::cout
            << "Empty and single-member queues: PASS\n";

        expectInvalid([&] {
            PuzzleSelector invalid({
                records.front(),
                records.front()
            });
        });

        expectInvalid([&] {
            auto record = records.front();
            record.id = "different-id";

            PuzzleSelector invalid({
                records.front(), record
            });
        });

        expectInvalid([&] {
            auto record = records.front();
            record.id.clear();
            PuzzleSelector invalid({record});
        });

        expectInvalid([&] {
            auto record = records.front();
            record.puzzle = "123";
            PuzzleSelector invalid({record});
        });

        expectInvalid([&] {
            auto record = records.front();
            record.puzzle[0] = 'X';
            PuzzleSelector invalid({record});
        });

        expectInvalid([&] {
            auto record = records.front();

            record.difficulty =
                static_cast<Difficulty>(99);

            PuzzleSelector invalid({record});
        });

        expectInvalid([&] {
            selector.next(
                static_cast<Difficulty>(99)
            );
        });

        std::cout
            << "Invalid input rejection: PASS\n";

        std::cout
            << "\n=== PUZZLE SELECTOR SUMMARY ===\n"
            << "Catalog puzzles: "
            << selector.size() << '\n'
            << "Full-cycle selections: "
            << selections << '\n'
            << "Complete cycles: 400\n"
            << "Assertions passed: "
            << checks << '\n'
            << "Failures: 0\n";

        return 0;

    } catch (const std::exception& error) {
        std::cerr
            << "FAIL: " << error.what() << '\n';

        return 1;
    }
}
