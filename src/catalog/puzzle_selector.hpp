// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace sudoku8020 {

enum class Difficulty : std::size_t {
    Easy = 0,
    Medium,
    Hard,
    Expert
};

struct PuzzleRecord {
    std::string id;
    Difficulty difficulty;
    std::string puzzle;
};

struct PuzzleQueueSnapshot {
    std::vector<std::string> order;

    std::size_t cursor = 0;

    std::optional<std::string> last;
};

using PuzzleSelectorSnapshot =
    std::array<PuzzleQueueSnapshot, 4>;

class PuzzleSelector {
public:
    explicit PuzzleSelector(
        std::vector<PuzzleRecord> records,
        std::uint32_t seed = std::random_device{}()
    );

    std::optional<PuzzleRecord> next(
        Difficulty difficulty
    );

    std::optional<PuzzleRecord> find(
        const std::string& id
    ) const;

    std::size_t count(
        Difficulty difficulty
    ) const;

    std::size_t remaining(
        Difficulty difficulty
    ) const;

    std::size_t size() const noexcept;

    PuzzleSelectorSnapshot snapshot() const;

    bool restore(
        const PuzzleSelectorSnapshot& state
    );

private:
    struct Queue {
        std::vector<std::size_t> members;
        std::vector<std::size_t> shuffled;
        std::size_t cursor = 0;
        std::optional<std::size_t> last;
    };

    std::vector<PuzzleRecord> records_;
    std::array<Queue, 4> queues_;
    std::mt19937 random_;

    static std::size_t indexOf(
        Difficulty difficulty
    );

    void refill(Queue& queue);
};

} // namespace sudoku8020
