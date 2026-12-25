// SPDX-License-Identifier: GPL-3.0-or-later

#include "gamecontroller.hpp"

#include <QCoreApplication>
#include <QThread>
#include <QString>
#include <iostream>
#include <cstdlib>

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const char* description)
{
    if (condition) {
        ++passed;
        std::cout << "PASS: ";
    } else {
        ++failed;
        std::cout << "FAIL: ";
    }

    std::cout << description << std::endl;
}

void waitMilliseconds(unsigned long milliseconds)
{
    QThread::msleep(milliseconds);
    QCoreApplication::processEvents();
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    GameController controller;

    check(
        controller.elapsedSeconds() == 0,
        "Initial elapsed time is zero"
    );

    check(
        controller.hintsUsed() == 0,
        "Initial hint count is zero"
    );

    check(
        !controller.timerRunning(),
        "Timer stopped without puzzle"
    );

    check(
        controller.loadDemo(),
        "Load practice puzzle"
    );

    check(
        controller.timerRunning(),
        "Timer starts on puzzle load"
    );

    check(
        controller.elapsedSeconds() == 0,
        "New puzzle begins at zero"
    );

    waitMilliseconds(1250);

    check(
        controller.elapsedSeconds() >= 1,
        "Elapsed time advances during gameplay"
    );

    controller.setSessionPaused(true);

    check(
        !controller.timerRunning(),
        "Pause stops timer"
    );

    const int pausedTime =
        controller.elapsedSeconds();

    waitMilliseconds(1250);

    check(
        controller.elapsedSeconds() == pausedTime,
        "Elapsed time remains frozen while paused"
    );

    controller.setSessionPaused(true);

    check(
        controller.elapsedSeconds() == pausedTime,
        "Repeated pause preserves elapsed time"
    );

    controller.setSessionPaused(false);

    check(
        controller.timerRunning(),
        "Resume restarts timer"
    );

    waitMilliseconds(1250);

    check(
        controller.elapsedSeconds() > pausedTime,
        "Resumed timer accumulates elapsed time"
    );

    check(
        controller.selectCell(0),
        "Select fixed clue"
    );

    check(
        !controller.hint(),
        "Hint rejected on fixed clue"
    );

    check(
        controller.hintsUsed() == 0,
        "Rejected hint is not counted"
    );

    check(
        controller.selectCell(2),
        "Select editable cell"
    );

    check(
        controller.hint(),
        "Successful hint"
    );

    check(
        controller.hintsUsed() == 1,
        "Successful hint increments counter"
    );

    check(
        controller.undo(),
        "Undo successful hint"
    );

    check(
        controller.hintsUsed() == 1,
        "Undo does not erase hint usage"
    );

    check(
        controller.redo(),
        "Redo successful hint"
    );

    check(
        controller.hintsUsed() == 1,
        "Redo does not double-count hint"
    );

    const int beforeInvalid =
        controller.elapsedSeconds();

    check(
        !controller.loadPuzzle(
            QStringLiteral("invalid")),
        "Reject invalid replacement puzzle"
    );

    check(
        controller.hintsUsed() == 1,
        "Rejected puzzle preserves hint count"
    );

    check(
        controller.elapsedSeconds() >= beforeInvalid,
        "Rejected puzzle preserves elapsed time"
    );

    check(
        controller.timerRunning(),
        "Rejected puzzle preserves running timer"
    );

    check(
        controller.reset(),
        "Reset current puzzle"
    );

    check(
        controller.elapsedSeconds() == 0,
        "Reset clears elapsed time"
    );

    check(
        controller.hintsUsed() == 0,
        "Reset clears hint count"
    );

    check(
        controller.timerRunning(),
        "Reset restarts timer"
    );

    // An unchanged puzzle does not require a reset.
    // Make a real edit before testing paused reset.

    controller.selectCell(2);

    check(
        controller.selected() == 2,
        "Select editable cell before paused reset"
    );

    check(
        controller.enterDigit(4),
        "Modify puzzle before paused reset"
    );

    controller.setSessionPaused(true);

    check(
        controller.reset(),
        "Reset modified puzzle while paused"
    );

    check(
        !controller.timerRunning(),
        "Reset preserves pause state"
    );

    check(
        controller.elapsedSeconds() == 0,
        "Paused reset clears elapsed time"
    );

    check(
        controller.hintsUsed() == 0,
        "Paused reset clears hint count"
    );

    controller.setSessionPaused(false);

    check(
        controller.timerRunning(),
        "Resume after paused reset starts timer"
    );

    const QString nearlyComplete = QStringLiteral(
        "034678912"
        "672195348"
        "198342567"
        "859761423"
        "426853791"
        "713924856"
        "961537284"
        "287419635"
        "345286179"
    );

    check(
        controller.loadPuzzle(nearlyComplete),
        "Load deterministic one-cell puzzle"
    );

    check(
        !controller.completed(),
        "One-cell puzzle initially incomplete"
    );

    check(
        controller.selected() == 0,
        "Final editable cell automatically selected"
    );

    int completionSignals = 0;
    bool stoppedAtCompletion = false;

    QObject::connect(
        &controller,
        &GameController::puzzleCompleted,
        [&]() {
            ++completionSignals;
            stoppedAtCompletion =
                !controller.timerRunning();
        }
    );

    waitMilliseconds(1250);

    check(
        controller.enterDigit(5),
        "Enter final correct digit"
    );

    check(
        controller.completed(),
        "Puzzle marked completed"
    );

    check(
        !controller.timerRunning(),
        "Completion stops timer"
    );

    check(
        completionSignals == 1,
        "Completion emits exactly one signal"
    );

    check(
        stoppedAtCompletion,
        "Timer stopped before completion signal"
    );

    const int completedTime =
        controller.elapsedSeconds();

    check(
        completedTime >= 1,
        "Completion preserves elapsed time"
    );

    waitMilliseconds(1250);

    check(
        controller.elapsedSeconds() == completedTime,
        "Completed puzzle time remains frozen"
    );

    controller.setSessionPaused(true);
    controller.setSessionPaused(false);

    check(
        !controller.timerRunning(),
        "Resume cannot restart completed puzzle"
    );

    check(
        controller.undo(),
        "Undo final digit"
    );

    check(
        !controller.completed(),
        "Undo reopens completed puzzle"
    );

    check(
        controller.timerRunning(),
        "Undo completion resumes timer"
    );

    waitMilliseconds(1250);

    check(
        controller.elapsedSeconds() > completedTime,
        "Undo completion preserves and extends time"
    );

    check(
        controller.redo(),
        "Redo final digit"
    );

    check(
        controller.completed(),
        "Redo restores completion"
    );

    check(
        !controller.timerRunning(),
        "Redo completion stops timer"
    );

    check(
        completionSignals == 2,
        "Redo emits a new completion signal"
    );

    check(
        controller.loadPuzzle(nearlyComplete),
        "Reload one-cell puzzle"
    );

    check(
        controller.selected() == 0,
        "Final hint cell automatically selected"
    );

    check(
        controller.hint(),
        "Complete puzzle using hint"
    );

    check(
        controller.completed(),
        "Hint can complete puzzle"
    );

    check(
        controller.hintsUsed() == 1,
        "Final successful hint counted"
    );

    check(
        !controller.timerRunning(),
        "Hint completion stops timer"
    );

    check(
        controller.initializeCatalog(),
        "Initialize full puzzle catalog"
    );

    check(
        controller.newGame(QStringLiteral("easy")),
        "Start catalog puzzle after completion"
    );

    check(
        controller.elapsedSeconds() == 0,
        "Catalog puzzle resets elapsed time"
    );

    check(
        controller.hintsUsed() == 0,
        "Catalog puzzle resets hint count"
    );

    check(
        controller.timerRunning(),
        "Catalog puzzle restarts timer"
    );

    check(
        !controller.completed(),
        "Catalog puzzle starts incomplete"
    );

    std::cout
        << "\n=== SESSION STATISTICS RESULTS ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n'
        << std::endl;

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
