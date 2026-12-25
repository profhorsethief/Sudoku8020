// SPDX-License-Identifier: GPL-3.0-or-later

#include "catalog_loader.hpp"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>

#include <stdexcept>

namespace sudoku8020 {

namespace {

Difficulty parseDifficulty(const QString& level)
{
    if (level == QStringLiteral("easy")) {
        return Difficulty::Easy;
    }

    if (level == QStringLiteral("medium")) {
        return Difficulty::Medium;
    }

    if (level == QStringLiteral("hard")) {
        return Difficulty::Hard;
    }

    if (level == QStringLiteral("expert")) {
        return Difficulty::Expert;
    }

    throw std::runtime_error(
        "Unknown catalog difficulty"
    );
}

QString requireString(
    const QJsonObject& object,
    const QString& key
) {
    const auto value = object.value(key);

    if (!value.isString() ||
        value.toString().isEmpty()) {

        throw std::runtime_error(
            "Missing or invalid catalog string: " +
            key.toStdString()
        );
    }

    return value.toString();
}

} // namespace

std::vector<PuzzleRecord> parsePuzzleCatalog(
    const QByteArray& data
) {
    QJsonParseError error;

    const auto document =
        QJsonDocument::fromJson(data, &error);

    if (error.error != QJsonParseError::NoError ||
        !document.isObject()) {

        throw std::runtime_error(
            "Invalid puzzle catalog JSON"
        );
    }

    const auto root = document.object();

    if (root.value("schema_version").toDouble(-1)
        != 1.0) {

        throw std::runtime_error(
            "Unsupported puzzle catalog schema"
        );
    }

    if (root.value("catalog_version").toDouble(-1)
        != 1.0) {

        throw std::runtime_error(
            "Unsupported puzzle catalog version"
        );
    }

    if (!root.value("puzzles").isArray()) {
        throw std::runtime_error(
            "Missing puzzle collection"
        );
    }

    const auto puzzles =
        root.value("puzzles").toArray();

    if (puzzles.isEmpty()) {
        throw std::runtime_error(
            "Empty puzzle catalog"
        );
    }

    if (root.value("puzzle_count").toDouble(-1)
        != static_cast<double>(puzzles.size())) {

        throw std::runtime_error(
            "Catalog puzzle count mismatch"
        );
    }

    std::vector<PuzzleRecord> records;

    records.reserve(
        static_cast<std::size_t>(puzzles.size())
    );

    for (const auto& value : puzzles) {
        if (!value.isObject()) {
            throw std::runtime_error(
                "Invalid puzzle record"
            );
        }

        const auto object = value.toObject();

        const auto id = requireString(
            object, QStringLiteral("id")
        );

        const auto puzzle = requireString(
            object, QStringLiteral("puzzle")
        );

        const auto difficulty = parseDifficulty(
            requireString(
                object,
                QStringLiteral("difficulty")
            )
        );

        records.push_back({
            id.toStdString(),
            difficulty,
            puzzle.toStdString()
        });
    }

    // Reuse the native selector's structural validation.
    // Reject duplicate IDs, duplicate boards and
    // malformed puzzle encodings before returning.

    const PuzzleSelector validated(records, 0);

    if (validated.size() != records.size()) {
        throw std::runtime_error(
            "Catalog validation mismatch"
        );
    }

    return records;
}

std::vector<PuzzleRecord> loadPuzzleCatalog(
    const QString& path
) {
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly)) {
        throw std::runtime_error(
            "Cannot open puzzle catalog: " +
            path.toStdString()
        );
    }

    const auto data = file.readAll();

    if (file.error() != QFileDevice::NoError) {
        throw std::runtime_error(
            "Cannot read puzzle catalog"
        );
    }

    return parsePuzzleCatalog(data);
}

} // namespace sudoku8020
