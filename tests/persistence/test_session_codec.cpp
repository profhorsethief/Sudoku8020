// SPDX-License-Identifier: GPL-3.0-or-later

#include "gamecontroller.hpp"
#include "save_store.hpp"
#include "session_codec.hpp"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QThread>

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
    const QJsonObject before =
        controller.exportSession();

    return !controller.restoreSession(invalid) &&
        controller.exportSession() == before;
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    QTemporaryDir temporary;

    if (!temporary.isValid())
        return EXIT_FAILURE;

    const QString path =
        temporary.path() + "/session.json";

    GameController source;

    check(
        source.exportSession().isEmpty(),
        "No saved session without active puzzle"
    );

    source.setSessionPaused(true);

    check(
        source.loadDemo(),
        "Load practice fixture"
    );

    source.setAutoRemoveNotes(true);

    check(
        source.hint(),
        "Record a successful hint"
    );

    source.selectCell(3);
    source.toggleMode();

    check(
        source.enterDigit(7),
        "Record first pencil mark"
    );

    check(
        source.enterDigit(8),
        "Record second pencil mark"
    );

    check(
        source.undo(),
        "Create persistent redo transaction"
    );

    QJsonObject state = source.exportSession();

    // Deterministic nonzero time, including milliseconds.
    state.insert("elapsedMilliseconds", 123456);

    check(
        !state.isEmpty(),
        "Export full controller session"
    );

    check(
        SessionCodec::decode(state).has_value(),
        "Decode valid session"
    );

    check(
        SaveStore::write(path, state),
        "Write controller session to atomic storage"
    );

    const auto saved = SaveStore::read(path);

    check(
        saved.loaded() && saved.payload == state,
        "Read exact saved controller session"
    );

    GameController restored;

    restored.setSessionPaused(true);

    check(
        restored.restoreSession(saved.payload),
        "Restore saved session into new controller"
    );

    check(
        restored.cells() == source.cells(),
        "Restore all cell values and pencil marks"
    );

    check(
        restored.puzzleId() ==
            QStringLiteral("practice-demo"),
        "Restore stable practice identity"
    );

    check(
        restored.difficulty() ==
            QStringLiteral("practice"),
        "Restore difficulty"
    );

    check(
        restored.elapsedSeconds() == 123,
        "Restore elapsed playing time"
    );

    check(
        restored.hintsUsed() == 1,
        "Restore hint count"
    );

    check(
        !restored.timerRunning(),
        "Restore while paused does not start timer"
    );

    check(
        restored.pencilMode() &&
        restored.selected() == 3 &&
        restored.autoRemoveNotes(),
        "Restore input mode, cursor and gameplay preference"
    );

    check(
        restored.canUndo() && restored.canRedo(),
        "Restore undo and redo availability"
    );

    check(
        restored.exportSession() == state,
        "Exact session round trip including milliseconds"
    );

    const bool sourceRedo = source.redo();
    const bool restoredRedo = restored.redo();

    check(
        sourceRedo && restoredRedo &&
        restored.cells() == source.cells(),
        "Redo restored transaction"
    );

    const bool sourceUndo = source.undo();
    const bool restoredUndo = restored.undo();

    check(
        sourceUndo && restoredUndo &&
        restored.cells() == source.cells(),
        "Undo restored transaction"
    );

    restored.setSessionPaused(false);

    check(
        restored.timerRunning(),
        "Resume timer after restoration"
    );

    QThread::msleep(100);

    restored.setSessionPaused(true);

    check(
        restored.exportSession()
            .value("elapsedMilliseconds").toDouble()
            >= 123506,
        "Restored timer accumulates additional playing time"
    );

    QJsonObject invalid = state;

    invalid.insert("schema", 2);

    check(
        rejectUnchanged(restored, invalid),
        "Reject unsupported session schema"
    );

    invalid = state;
    invalid.insert("elapsedMilliseconds", -1);

    check(
        rejectUnchanged(restored, invalid),
        "Reject negative elapsed time"
    );

    invalid = state;
    invalid.insert("elapsedMilliseconds", 1.5);

    check(
        rejectUnchanged(restored, invalid),
        "Reject fractional elapsed milliseconds"
    );

    invalid = state;
    invalid.insert("hintsUsed", -1);

    check(
        rejectUnchanged(restored, invalid),
        "Reject negative hint count"
    );

    invalid = state;
    invalid.insert("puzzleId", QStringLiteral("wrong"));

    check(
        rejectUnchanged(restored, invalid),
        "Reject mismatched practice identity"
    );

    invalid = state;

    QJsonObject game =
        invalid.value("game").toObject();

    game.insert("selected", 81);
    invalid.insert("game", game);

    check(
        rejectUnchanged(restored, invalid),
        "Reject invalid selection transactionally"
    );

    invalid = state;
    game = invalid.value("game").toObject();

    game.insert("mode", QStringLiteral("invalid"));
    invalid.insert("game", game);

    check(
        rejectUnchanged(restored, invalid),
        "Reject unknown input mode"
    );

    invalid = state;
    game = invalid.value("game").toObject();

    QJsonObject board =
        game.value("current").toObject();

    QJsonArray notes =
        board.value("notes").toArray();

    notes.replace(3, 512);

    board.insert("notes", notes);
    game.insert("current", board);
    invalid.insert("game", game);

    check(
        rejectUnchanged(restored, invalid),
        "Reject out-of-range serialized note mask"
    );

    invalid = state;
    game = invalid.value("game").toObject();

    board = game.value("current").toObject();

    QString values =
        board.value("values").toString();

    values[0] = QLatin1Char('9');

    board.insert("values", values);
    game.insert("current", board);
    invalid.insert("game", game);

    check(
        rejectUnchanged(restored, invalid),
        "Reject modification of immutable clue"
    );

    invalid = state;
    game = invalid.value("game").toObject();

    QJsonArray excess;

    for (int i = 0; i < 1001; ++i)
        excess.append(game.value("current"));

    game.insert("undo", excess);
    invalid.insert("game", game);

    check(
        rejectUnchanged(restored, invalid),
        "Reject oversized serialized history"
    );

    GameController catalog;

    catalog.setSessionPaused(true);

    check(
        catalog.initializeCatalog() &&
        catalog.newGame(QStringLiteral("easy")),
        "Create catalog-backed saved session"
    );

    const QJsonObject catalogState =
        catalog.exportSession();

    check(
        restored.initializeCatalog(),
        "Initialize catalog for identity validation"
    );

    check(
        restored.restoreSession(catalogState),
        "Restore genuine catalog puzzle"
    );

    check(
        restored.puzzleId() == catalog.puzzleId() &&
        restored.cells() == catalog.cells(),
        "Preserve exact catalog identity and puzzle"
    );

    invalid = catalogState;
    invalid.insert("difficulty", QStringLiteral("medium"));

    check(
        rejectUnchanged(restored, invalid),
        "Reject incorrect catalog difficulty"
    );

    invalid = catalogState;
    invalid.insert("puzzleId", QStringLiteral("unknown"));

    check(
        rejectUnchanged(restored, invalid),
        "Reject unknown catalog identifier"
    );

    invalid = catalogState;

    invalid.insert("game", state.value("game"));

    check(
        rejectUnchanged(restored, invalid),
        "Reject catalog puzzle with mismatched clues"
    );

    GameController complete;

    complete.setSessionPaused(true);

    check(
        complete.loadPuzzle(QStringLiteral(
            "034678912"
            "672195348"
            "198342567"
            "859761423"
            "426853791"
            "713924856"
            "961537284"
            "287419635"
            "345286179"
        )),
        "Load completion fixture"
    );

    check(
        complete.hint() && complete.completed(),
        "Complete fixture with hint"
    );

    GameController completedRestore;

    int completionSignals = 0;

    QObject::connect(
        &completedRestore,
        &GameController::puzzleCompleted,
        [&completionSignals]() {
            ++completionSignals;
        }
    );

    check(
        completedRestore.restoreSession(
            complete.exportSession()
        ),
        "Restore completed session"
    );

    check(
        completedRestore.completed() &&
        !completedRestore.timerRunning() &&
        completedRestore.hintsUsed() == 1,
        "Restore completion statistics and stopped timer"
    );

    check(
        completionSignals == 0,
        "Restoration is not counted as new completion"
    );

    check(
        completedRestore.undo() &&
        completedRestore.timerRunning(),
        "Undo restored completion restarts timer"
    );

    check(
        completedRestore.redo() &&
        completedRestore.completed() &&
        !completedRestore.timerRunning() &&
        completionSignals == 1,
        "Redo completion remains functional"
    );

    Game full;

    check(
        full.load(
            "530070000"
            "600195000"
            "098000060"
            "800060003"
            "400803001"
            "700020006"
            "060000280"
            "000419005"
            "000080079"
        ) == SolveStatus::Unique,
        "Load full-capacity persistence fixture"
    );

    bool recorded = true;

    for (int i = 0; i < 1100; ++i) {
        if (full.enterDigit(i % 2 + 1) !=
            ActionResult::Applied) {
            recorded = false;
            break;
        }
    }

    for (int i = 0; i < 200; ++i)
        recorded = full.undo() && recorded;

    check(
        recorded &&
        full.undoCount() == 800 &&
        full.redoCount() == 200,
        "Prepare 1000-transaction serialized history"
    );

    const auto fullSnapshot = full.snapshot();

    if (!fullSnapshot)
        return EXIT_FAILURE;

    SessionSnapshot fullState;

    fullState.game = *fullSnapshot;
    fullState.puzzleId = QStringLiteral("custom");
    fullState.difficulty = QStringLiteral("custom");
    fullState.elapsedMilliseconds = 987654;
    fullState.hintsUsed = 12;

    const QJsonObject fullJson =
        SessionCodec::encode(fullState);

    check(
        SaveStore::write(path, fullJson),
        "Write full-capacity session file"
    );

    const auto fullSaved = SaveStore::read(path);

    GameController fullRestore;

    fullRestore.setSessionPaused(true);

    check(
        fullSaved.loaded() &&
        fullRestore.restoreSession(fullSaved.payload),
        "Restore full-capacity session from disk"
    );

    check(
        fullRestore.exportSession() == fullJson,
        "Exact 1000-transaction JSON round trip"
    );

    std::cout
        << "\n=== SESSION CODEC TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n'
        << "Full-history payload bytes: "
        << QJsonDocument(fullJson).toJson(
            QJsonDocument::Compact
        ).size()
        << '\n';

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
