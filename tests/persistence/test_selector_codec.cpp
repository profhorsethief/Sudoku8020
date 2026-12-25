// SPDX-License-Identifier: GPL-3.0-or-later

#include "catalog_loader.hpp"
#include "gamecontroller.hpp"
#include "selector_codec.hpp"
#include "save_store.hpp"

#include <QCoreApplication>
#include <QJsonArray>
#include <QTemporaryDir>

#include <algorithm>
#include <cstdlib>
#include <iostream>

using namespace sudoku8020;

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const char* label)
{
    if (condition) {
        ++passed;
        std::cout << "PASS: " << label << '\n';
    } else {
        ++failed;
        std::cout << "FAIL: " << label << '\n';
    }
}

bool rejectUnchanged(
    GameController& controller,
    const QJsonObject& invalid
)
{
    const auto before =
        controller.exportSelection();

    return !controller.restoreSelection(invalid) &&
        controller.exportSelection() == before;
}

QJsonObject replaceQueue(
    QJsonObject object,
    const QString& level,
    const QJsonObject& queue
)
{
    QJsonObject queues =
        object.value("queues").toObject();

    queues.insert(level, queue);
    object.insert("queues", queues);

    return object;
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    auto records = loadPuzzleCatalog(
        QStringLiteral(":/puzzles/catalog.json")
    );

    check(
        records.size() == 290,
        "Load complete puzzle inventory"
    );

    PuzzleSelector original(records, 12345);

    check(
        original.next(Difficulty::Easy).has_value(),
        "Consume Easy puzzle"
    );

    check(
        original.next(Difficulty::Medium).has_value(),
        "Consume Medium puzzle"
    );

    check(
        original.next(Difficulty::Hard).has_value(),
        "Consume Hard puzzle"
    );

    check(
        original.next(Difficulty::Expert).has_value(),
        "Consume Expert puzzle"
    );

    const auto snapshot = original.snapshot();

    const QJsonObject encoded =
        SelectorCodec::encode(snapshot);

    const auto decoded =
        SelectorCodec::decode(encoded);

    check(
        decoded.has_value(),
        "Decode all four puzzle queues"
    );

    if (!decoded)
        return EXIT_FAILURE;

    // Stable identifiers must work independently of
    // the physical record order in the catalog.
    std::reverse(records.begin(), records.end());

    PuzzleSelector restored(records, 98765);

    check(
        restored.restore(*decoded),
        "Restore queues against reordered catalog"
    );

    check(
        SelectorCodec::encode(restored.snapshot()) ==
            encoded,
        "Exact native queue round trip"
    );

    bool allMatch = true;
    bool boundaries = true;

    std::size_t compared = 0;

    for (std::size_t i = 0; i < 4; ++i) {
        const auto difficulty =
            static_cast<Difficulty>(i);

        std::string last;

        while (original.remaining(difficulty) > 0) {
            const auto a = original.next(difficulty);
            const auto b = restored.next(difficulty);

            if (!a || !b || a->id != b->id) {
                allMatch = false;
                break;
            }

            last = a->id;
            ++compared;
        }

        if (restored.remaining(difficulty) != 0)
            allMatch = false;

        const auto next = restored.next(difficulty);

        if (!next || next->id == last)
            boundaries = false;
    }

    check(
        allMatch && compared == 286,
        "Preserve all remaining current-cycle selections"
    );

    check(
        boundaries,
        "Avoid immediate repetition at every refill boundary"
    );

    GameController source;

    source.setSessionPaused(true);

    check(
        source.initializeCatalog(),
        "Initialize controller catalog"
    );

    check(
        source.newGame(QStringLiteral("easy")) &&
        source.newGame(QStringLiteral("easy")) &&
        source.newGame(QStringLiteral("medium")) &&
        source.newGame(QStringLiteral("expert")),
        "Advance independent controller queues"
    );

    const QJsonObject state =
        source.exportSelection();

    QTemporaryDir temporary;

    if (!temporary.isValid())
        return EXIT_FAILURE;

    const QString path =
        temporary.path() + "/queues.json";

    check(
        SaveStore::write(path, state),
        "Persist selector queues using atomic storage"
    );

    const auto loaded = SaveStore::read(path);

    check(
        loaded.loaded() && loaded.payload == state,
        "Read exact saved selector queues"
    );

    GameController controller;

    controller.setSessionPaused(true);

    check(
        controller.exportSelection().isEmpty(),
        "Uninitialized controller has no selection state"
    );

    check(
        controller.initializeCatalog(),
        "Initialize replacement controller"
    );

    check(
        controller.restoreSelection(loaded.payload),
        "Restore selection state into new controller"
    );

    check(
        controller.exportSelection() == state,
        "Exact controller queue restoration"
    );

    check(
        controller.remainingPuzzles("easy") == 78 &&
        controller.remainingPuzzles("medium") == 79 &&
        controller.remainingPuzzles("hard") == 80 &&
        controller.remainingPuzzles("expert") == 49,
        "Restore independent difficulty positions"
    );

    check(
        controller.restoreSession(
            source.exportSession()
        ),
        "Restore active puzzle alongside selection queues"
    );

    check(
        source.newGame(QStringLiteral("easy")) &&
        controller.newGame(QStringLiteral("easy")) &&
        source.puzzleId() == controller.puzzleId(),
        "Next puzzle matches after restart"
    );

    QJsonObject invalid = state;

    invalid.insert("schema", 2);

    check(
        rejectUnchanged(controller, invalid),
        "Reject unsupported selector schema"
    );

    invalid = state;

    QJsonObject queues =
        invalid.value("queues").toObject();

    queues.remove("hard");
    invalid.insert("queues", queues);

    check(
        rejectUnchanged(controller, invalid),
        "Reject missing difficulty queue"
    );

    const QJsonObject easy =
        state.value("queues").toObject()
            .value("easy").toObject();

    QJsonObject queue = easy;

    queue.insert("cursor", 81);

    check(
        rejectUnchanged(
            controller,
            replaceQueue(state, "easy", queue)
        ),
        "Reject cursor beyond queue capacity"
    );

    queue = easy;
    queue.insert("cursor", 1.5);

    check(
        rejectUnchanged(
            controller,
            replaceQueue(state, "easy", queue)
        ),
        "Reject fractional queue cursor"
    );

    queue = easy;

    QJsonArray order =
        easy.value("order").toArray();

    order.replace(5, order.at(6));
    queue.insert("order", order);

    check(
        rejectUnchanged(
            controller,
            replaceQueue(state, "easy", queue)
        ),
        "Reject duplicate puzzle identifiers"
    );

    queue = easy;
    order = easy.value("order").toArray();

    order.replace(5, QStringLiteral("nonexistent"));
    queue.insert("order", order);

    check(
        rejectUnchanged(
            controller,
            replaceQueue(state, "easy", queue)
        ),
        "Reject unknown puzzle identifier"
    );

    queue = easy;
    order = easy.value("order").toArray();

    const QJsonArray mediumOrder =
        state.value("queues").toObject()
            .value("medium").toObject()
            .value("order").toArray();

    order.replace(5, mediumOrder.at(0));
    queue.insert("order", order);

    check(
        rejectUnchanged(
            controller,
            replaceQueue(state, "easy", queue)
        ),
        "Reject puzzle belonging to another difficulty"
    );

    queue = easy;

    queue.insert(
        "last",
        QStringLiteral("invalid")
    );

    check(
        rejectUnchanged(
            controller,
            replaceQueue(state, "easy", queue)
        ),
        "Reject inconsistent last-selected puzzle"
    );

    queue = easy;
    queue.remove("last");

    check(
        rejectUnchanged(
            controller,
            replaceQueue(state, "easy", queue)
        ),
        "Reject missing last-selected field"
    );

    queue = easy;
    order = easy.value("order").toArray();

    order.removeLast();
    queue.insert("order", order);

    check(
        rejectUnchanged(
            controller,
            replaceQueue(state, "easy", queue)
        ),
        "Reject incomplete inventory"
    );

    std::cout
        << "\n=== PERSISTENT SELECTOR TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n'
        << "Future selections compared: "
        << compared << '\n';

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
