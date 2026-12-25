// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "completion_records.hpp"

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

#include <cmath>

namespace sudoku8020 {

class CompletionCodec {
public:
    static constexpr int SchemaVersion = 1;

    static QJsonObject encode(const CompletionRecords& ledger)
    {
        QJsonArray rows;
        for (const auto& entry : ledger.entries()) {
            const auto& record = entry.second;
            QJsonObject row;
            row.insert("id", QString::fromStdString(entry.first));
            row.insert("difficulty", static_cast<int>(record.difficulty));
            row.insert("bestMilliseconds",
                       static_cast<double>(record.bestMilliseconds));
            row.insert("bestHints", record.bestHints);
            row.insert("hintFreeMilliseconds", record.hintFreeMilliseconds
                ? QJsonValue(static_cast<double>(*record.hintFreeMilliseconds))
                : QJsonValue(QJsonValue::Null));
            rows.append(row);
        }
        QJsonObject object;
        object.insert("schema", SchemaVersion);
        object.insert("records", rows);
        return object;
    }

    static std::optional<CompletionRecords> decode(
        const QJsonObject& object, const PuzzleSelector& selector)
    {
        std::int64_t schema = 0;
        if (!integer(object.value("schema"), SchemaVersion, schema) ||
            schema != SchemaVersion || !object.value("records").isArray())
            return std::nullopt;

        const auto rows = object.value("records").toArray();
        if (rows.size() > static_cast<int>(CompletionRecords::MaxRecords))
            return std::nullopt;

        CompletionRecords result;
        for (const auto& item : rows) {
            if (!item.isObject())
                return std::nullopt;
            const auto row = item.toObject();
            if (!row.value("id").isString())
                return std::nullopt;
            const auto id = row.value("id").toString().toStdString();
            if (id.empty() || id.size() > 128 || result.entries().count(id))
                return std::nullopt;
            const auto puzzle = selector.find(id);
            std::int64_t difficulty = 0, best = 0, hints = 0, clean = 0;
            if (!puzzle ||
                !integer(row.value("difficulty"), 3, difficulty) ||
                static_cast<Difficulty>(difficulty) != puzzle->difficulty ||
                !integer(row.value("bestMilliseconds"),
                         CompletionRecords::MaxElapsedMilliseconds, best) ||
                !integer(row.value("bestHints"), CompletionRecords::MaxHints, hints))
                return std::nullopt;
            const auto cleanValue = row.value("hintFreeMilliseconds");
            if (cleanValue.isNull()) {
                if (hints == 0)
                    return std::nullopt;
            } else {
                if (!integer(cleanValue, CompletionRecords::MaxElapsedMilliseconds, clean) ||
                    (hints == 0 ? clean != best : clean <= best))
                    return std::nullopt;
            }
            if (!result.remember(id, puzzle->difficulty, best, static_cast<int>(hints)))
                return std::nullopt;
            if (!cleanValue.isNull() && hints != 0 &&
                !result.remember(id, puzzle->difficulty, clean, 0))
                return std::nullopt;
        }
        return result;
    }

private:
    static bool integer(const QJsonValue& value, std::int64_t maximum,
                        std::int64_t& result)
    {
        if (!value.isDouble())
            return false;
        const double n = value.toDouble();
        if (!std::isfinite(n) || std::floor(n) != n || n < 0 ||
            n > static_cast<double>(maximum))
            return false;
        result = static_cast<std::int64_t>(n);
        return true;
    }
};

} // namespace sudoku8020
