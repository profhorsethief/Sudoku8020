// SPDX-License-Identifier: GPL-3.0-or-later

#include "puzzle_selector.hpp"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace sudoku8020 {

std::size_t PuzzleSelector::indexOf(
    Difficulty difficulty
) {
    const auto index =
        static_cast<std::size_t>(difficulty);

    if (index >= 4) {
        throw std::invalid_argument(
            "Invalid puzzle difficulty"
        );
    }

    return index;
}

PuzzleSelector::PuzzleSelector(
    std::vector<PuzzleRecord> records,
    std::uint32_t seed
)
    : records_(std::move(records)),
      random_(seed)
{
    std::unordered_set<std::string> ids;
    std::unordered_set<std::string> boards;

    for (std::size_t i = 0;
         i < records_.size(); ++i) {

        const auto& record = records_[i];

        if (record.id.empty()) {
            throw std::invalid_argument(
                "Empty puzzle identifier"
            );
        }

        if (!ids.insert(record.id).second) {
            throw std::invalid_argument(
                "Duplicate puzzle identifier"
            );
        }

        if (record.puzzle.size() != 81 ||
            record.puzzle.find_first_not_of(
                "0123456789"
            ) != std::string::npos) {

            throw std::invalid_argument(
                "Invalid puzzle encoding"
            );
        }

        if (!boards.insert(record.puzzle).second) {
            throw std::invalid_argument(
                "Duplicate puzzle board"
            );
        }

        queues_[indexOf(record.difficulty)]
            .members.push_back(i);
    }

    for (auto& queue : queues_) {
        refill(queue);
    }
}

void PuzzleSelector::refill(Queue& queue)
{
    queue.shuffled = queue.members;
    queue.cursor = 0;

    std::shuffle(
        queue.shuffled.begin(),
        queue.shuffled.end(),
        random_
    );

    if (queue.shuffled.size() > 1 &&
        queue.last &&
        queue.shuffled.front() == *queue.last) {

        std::uniform_int_distribution<std::size_t>
            distribution(
                1,
                queue.shuffled.size() - 1
            );

        std::swap(
            queue.shuffled.front(),
            queue.shuffled[distribution(random_)]
        );
    }
}

std::optional<PuzzleRecord> PuzzleSelector::next(
    Difficulty difficulty
) {
    auto& queue = queues_[indexOf(difficulty)];

    if (queue.members.empty()) {
        return std::nullopt;
    }

    if (queue.cursor == queue.shuffled.size()) {
        refill(queue);
    }

    const auto index =
        queue.shuffled[queue.cursor++];

    queue.last = index;

    return records_[index];
}

std::optional<PuzzleRecord> PuzzleSelector::find(
    const std::string& id
) const {
    const auto result = std::find_if(
        records_.begin(),
        records_.end(),
        [&id](const PuzzleRecord& record) {
            return record.id == id;
        }
    );

    if (result == records_.end()) {
        return std::nullopt;
    }

    return *result;
}

std::size_t PuzzleSelector::count(
    Difficulty difficulty
) const {
    return queues_[indexOf(difficulty)]
        .members.size();
}

std::size_t PuzzleSelector::remaining(
    Difficulty difficulty
) const {
    const auto& queue =
        queues_[indexOf(difficulty)];

    return queue.shuffled.size() - queue.cursor;
}

std::size_t PuzzleSelector::size() const noexcept
{
    return records_.size();
}

PuzzleSelectorSnapshot PuzzleSelector::snapshot() const
{
    PuzzleSelectorSnapshot result;

    for (std::size_t i = 0; i < queues_.size(); ++i) {
        const auto& queue = queues_[i];
        auto& state = result[i];

        state.cursor = queue.cursor;

        state.order.reserve(queue.shuffled.size());

        for (const auto index : queue.shuffled)
            state.order.push_back(records_[index].id);

        if (queue.last)
            state.last = records_[*queue.last].id;
    }

    return result;
}

bool PuzzleSelector::restore(
    const PuzzleSelectorSnapshot& state
)
{
    auto candidate = queues_;

    for (std::size_t i = 0; i < candidate.size(); ++i) {
        auto& queue = candidate[i];
        const auto& saved = state[i];

        if (saved.order.size() != queue.members.size() ||
            saved.cursor > saved.order.size())
            return false;

        if (saved.cursor == 0) {
            if (saved.last)
                return false;
        } else {
            if (!saved.last ||
                *saved.last != saved.order[saved.cursor - 1])
                return false;
        }

        std::unordered_set<std::size_t> seen;

        queue.shuffled.clear();
        queue.shuffled.reserve(saved.order.size());

        for (const auto& id : saved.order) {
            const auto found = std::find_if(
                records_.begin(),
                records_.end(),
                [&id](const PuzzleRecord& record) {
                    return record.id == id;
                }
            );

            if (found == records_.end() ||
                static_cast<std::size_t>(
                    found->difficulty
                ) != i)
                return false;

            const auto index =
                static_cast<std::size_t>(
                    std::distance(records_.begin(), found)
                );

            if (!seen.insert(index).second)
                return false;

            queue.shuffled.push_back(index);
        }

        queue.cursor = saved.cursor;
        queue.last.reset();

        if (saved.cursor > 0) {
            queue.last =
                queue.shuffled[saved.cursor - 1];
        }
    }

    // All four queues must validate before any change.
    queues_.swap(candidate);

    return true;
}

} // namespace sudoku8020
