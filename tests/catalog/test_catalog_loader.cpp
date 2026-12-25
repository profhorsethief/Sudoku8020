// SPDX-License-Identifier: GPL-3.0-or-later

#include "catalog_loader.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <array>
#include <iostream>
#include <stdexcept>

using namespace sudoku8020;

namespace {

int checks = 0;

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }

    ++checks;

    std::cout << "PASS: " << message << '\n';
}

template<typename Function>
void expectRejected(
    Function function,
    const char* message
) {
    bool rejected = false;

    try {
        function();
    } catch (const std::exception&) {
        rejected = true;
    }

    require(rejected, message);
}

QByteArray encode(const QJsonObject& object)
{
    return QJsonDocument(object).toJson(
        QJsonDocument::Compact
    );
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    try {
        const QString path =
            QStringLiteral(":/puzzles/catalog.json");

        const auto records =
            loadPuzzleCatalog(path);

        require(
            records.size() == 290,
            "Load 290 embedded puzzles"
        );

        PuzzleSelector selector(records, 8020);

        const std::array<Difficulty, 4> levels = {
            Difficulty::Easy,
            Difficulty::Medium,
            Difficulty::Hard,
            Difficulty::Expert
        };

        const std::array<std::size_t, 4> counts = {
            80, 80, 80, 50
        };

        for (std::size_t i = 0;
             i < levels.size(); ++i) {

            require(
                selector.count(levels[i]) == counts[i],
                "Correct difficulty inventory"
            );

            const auto record =
                selector.next(levels[i]);

            require(
                record &&
                record->difficulty == levels[i],
                "Select requested difficulty"
            );
        }

        require(
            selector.find("classic-1").has_value(),
            "Preserve stable classic identifier"
        );

        QFile file(path);

        require(
            file.open(QIODevice::ReadOnly),
            "Read embedded catalog bytes"
        );

        const auto root =
            QJsonDocument::fromJson(
                file.readAll()
            ).object();

        expectRejected([] {
            parsePuzzleCatalog("not-json");
        }, "Reject malformed JSON");

        expectRejected([] {
            parsePuzzleCatalog("[]");
        }, "Reject invalid root type");

        expectRejected([] {
            loadPuzzleCatalog(":/missing.json");
        }, "Reject missing resource");

        expectRejected([&] {
            auto changed = root;
            changed.insert("schema_version", 99);
            parsePuzzleCatalog(encode(changed));
        }, "Reject unsupported schema");

        expectRejected([&] {
            auto changed = root;
            changed.insert("schema_version", 1.5);
            parsePuzzleCatalog(encode(changed));
        }, "Reject fractional schema version");

        expectRejected([&] {
            auto changed = root;
            changed.insert("catalog_version", 99);
            parsePuzzleCatalog(encode(changed));
        }, "Reject unsupported catalog version");

        expectRejected([&] {
            auto changed = root;
            changed.insert("puzzle_count", 291);
            parsePuzzleCatalog(encode(changed));
        }, "Reject count mismatch");

        expectRejected([&] {
            auto changed = root;
            changed.remove("puzzles");
            parsePuzzleCatalog(encode(changed));
        }, "Reject missing puzzle array");

        expectRejected([&] {
            auto changed = root;
            changed.insert("puzzles", QJsonArray());
            changed.insert("puzzle_count", 0);
            parsePuzzleCatalog(encode(changed));
        }, "Reject empty catalog");

        expectRejected([&] {
            auto changed = root;
            auto array = changed.value("puzzles").toArray();
            array.replace(0, QJsonValue(123));
            changed.insert("puzzles", array);
            parsePuzzleCatalog(encode(changed));
        }, "Reject non-object record");

        expectRejected([&] {
            auto changed = root;
            auto array = changed.value("puzzles").toArray();
            auto record = array.at(0).toObject();
            record.remove("id");
            array.replace(0, record);
            changed.insert("puzzles", array);
            parsePuzzleCatalog(encode(changed));
        }, "Reject missing identifier");

        expectRejected([&] {
            auto changed = root;
            auto array = changed.value("puzzles").toArray();
            auto record = array.at(0).toObject();
            record.insert("difficulty", "unknown");
            array.replace(0, record);
            changed.insert("puzzles", array);
            parsePuzzleCatalog(encode(changed));
        }, "Reject unknown difficulty");

        expectRejected([&] {
            auto changed = root;
            auto array = changed.value("puzzles").toArray();
            auto record = array.at(0).toObject();
            record.insert("puzzle", "123");
            array.replace(0, record);
            changed.insert("puzzles", array);
            parsePuzzleCatalog(encode(changed));
        }, "Reject malformed puzzle encoding");

        expectRejected([&] {
            auto changed = root;
            auto array = changed.value("puzzles").toArray();
            array.replace(1, array.at(0));
            changed.insert("puzzles", array);
            parsePuzzleCatalog(encode(changed));
        }, "Reject duplicate identifier");

        expectRejected([&] {
            auto changed = root;
            auto array = changed.value("puzzles").toArray();
            auto record = array.at(0).toObject();
            record.insert("id", "duplicate-board");
            array.replace(1, record);
            changed.insert("puzzles", array);
            parsePuzzleCatalog(encode(changed));
        }, "Reject duplicate board");

        std::cout
            << "\n=== CATALOG LOADER SUMMARY ===\n"
            << "Passed: " << checks << '\n'
            << "Failed: 0\n";

        return 0;

    } catch (const std::exception& error) {
        std::cerr
            << "FAIL: " << error.what() << '\n';

        return 1;
    }
}
