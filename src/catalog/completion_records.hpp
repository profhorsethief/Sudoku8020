// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "puzzle_selector.hpp"

#include <cstdint>
#include <map>
#include <optional>
#include <string>

namespace sudoku8020 {

struct CompletionRecord {
    Difficulty difficulty;
    std::int64_t bestMilliseconds;
    int bestHints;
    std::optional<std::int64_t> hintFreeMilliseconds;
};

// One record per stable catalog ID, not one record per completion event.
class CompletionRecords {
public:
    static constexpr std::int64_t MaxElapsedMilliseconds =
        10LL * 365 * 24 * 60 * 60 * 1000;
    static constexpr int MaxHints = 1000000;
    static constexpr std::size_t MaxRecords = 290;

    bool remember(const std::string& id, Difficulty difficulty,
                  std::int64_t ms, int hints)
    {
        if (id.empty() || id.size() > 128 ||
            static_cast<std::size_t>(difficulty) > 3 ||
            ms < 0 || ms > MaxElapsedMilliseconds ||
            hints < 0 || hints > MaxHints)
            return false;

        const auto pos = records_.find(id);
        if (pos == records_.end()) {
            if (records_.size() >= MaxRecords)
                return false;
            records_.emplace(id, CompletionRecord{
                difficulty, ms, hints,
                hints == 0 ? std::optional<std::int64_t>(ms)
                           : std::nullopt
            });
            return true;
        }

        auto& record = pos->second;
        if (record.difficulty != difficulty)
            return false;

        bool changed = false;
        if (ms < record.bestMilliseconds ||
            (ms == record.bestMilliseconds && hints < record.bestHints)) {
            record.bestMilliseconds = ms;
            record.bestHints = hints;
            changed = true;
        }
        if (hints == 0 && (!record.hintFreeMilliseconds ||
                           ms < *record.hintFreeMilliseconds)) {
            record.hintFreeMilliseconds = ms;
            changed = true;
        }
        return changed;
    }

    const std::map<std::string, CompletionRecord>& entries() const noexcept
    {
        return records_;
    }

private:
    std::map<std::string, CompletionRecord> records_;
};

} // namespace sudoku8020
