// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "game.hpp"
#include "puzzle_selector.hpp"
#include "completion_records.hpp"

#include <memory>

#include <QElapsedTimer>
#include <QJsonObject>
#include <QTimer>
#include <QObject>
#include <QString>
#include <QVariantList>

class GameController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(
        QString puzzleId
        READ puzzleId
        NOTIFY puzzleIdentityChanged
    )

    Q_PROPERTY(
        QString difficulty
        READ difficulty
        NOTIFY puzzleIdentityChanged
    )

    Q_PROPERTY(
        bool catalogReady
        READ catalogReady
        NOTIFY catalogChanged
    )

    Q_PROPERTY(
        QVariantList cells
        READ cells
        NOTIFY boardChanged
    )

    Q_PROPERTY(
        int selected
        READ selected
        NOTIFY selectionChanged
    )

    Q_PROPERTY(
        bool pencilMode
        READ pencilMode
        NOTIFY modeChanged
    )

    Q_PROPERTY(
        bool completed
        READ completed
        NOTIFY boardChanged
    )

    Q_PROPERTY(
        bool canUndo
        READ canUndo
        NOTIFY boardChanged
    )

    Q_PROPERTY(
        bool canRedo
        READ canRedo
        NOTIFY boardChanged
    )

    Q_PROPERTY(
        bool autoRemoveNotes
        READ autoRemoveNotes
        WRITE setAutoRemoveNotes
        NOTIFY preferencesChanged
    )

    Q_PROPERTY(
        QString statusMessage
        READ statusMessage
        NOTIFY statusMessageChanged
    )

    Q_PROPERTY(
        int elapsedSeconds
        READ elapsedSeconds
        NOTIFY sessionStatisticsChanged
    )

    Q_PROPERTY(
        int hintsUsed
        READ hintsUsed
        NOTIFY sessionStatisticsChanged
    )

    Q_PROPERTY(
        bool timerRunning
        READ timerRunning
        NOTIFY sessionStatisticsChanged
    )

    Q_PROPERTY(
        QVariantList completionRecords
        READ completionRecords
        NOTIFY completionRecordsChanged
    )

public:
    QVariantList completionRecords() const;

    QJsonObject exportCompletionRecords() const;
    std::optional<sudoku8020::CompletionRecords> decodeCompletionRecords(
        const QJsonObject& object
    ) const;
    void installCompletionRecords(sudoku8020::CompletionRecords records);

    int elapsedSeconds() const;
    int hintsUsed() const;
    bool timerRunning() const;

    Q_INVOKABLE void setSessionPaused(bool paused);

    QJsonObject exportSession() const;

    QJsonObject exportSelection() const;

    bool restoreSelection(
        const QJsonObject& object
    );

    bool restoreSession(
        const QJsonObject& object
    );

    explicit GameController(
        QObject* parent = nullptr
    );

    QString puzzleId() const;
    QString difficulty() const;
    bool catalogReady() const;

    Q_INVOKABLE bool initializeCatalog();

    Q_INVOKABLE bool newGame(
        const QString& difficulty
    );

    Q_INVOKABLE int puzzleCount(
        const QString& difficulty
    ) const;

    Q_INVOKABLE int remainingPuzzles(
        const QString& difficulty
    ) const;

    QVariantList cells() const;

    int selected() const;

    bool pencilMode() const;
    bool completed() const;

    bool canUndo() const;
    bool canRedo() const;

    bool autoRemoveNotes() const;

    void setAutoRemoveNotes(bool enabled);

    QString statusMessage() const;

    Q_INVOKABLE bool loadPuzzle(
        const QString& puzzle
    );

    Q_INVOKABLE bool loadDemo();

    Q_INVOKABLE bool selectCell(int index);

    Q_INVOKABLE bool moveUp();
    Q_INVOKABLE bool moveDown();
    Q_INVOKABLE bool moveLeft();
    Q_INVOKABLE bool moveRight();

    Q_INVOKABLE void toggleMode();

    Q_INVOKABLE bool enterDigit(int digit);

    Q_INVOKABLE bool clearCell();
    Q_INVOKABLE bool hint();

    Q_INVOKABLE bool undo();
    Q_INVOKABLE bool redo();
    Q_INVOKABLE bool reset();

signals:
    void completionRecordsChanged();
    void sessionStatisticsChanged();

    void puzzleIdentityChanged();
    void catalogChanged();
    void boardChanged();
    void selectionChanged();
    void modeChanged();
    void preferencesChanged();
    void statusMessageChanged();
    void puzzleCompleted();

private:
    sudoku8020::Game game_;
    sudoku8020::CompletionRecords completionRecords_;
    void rememberCompletedPuzzle();

    QElapsedTimer sessionClock_;
    QTimer statisticsTicker_;

    qint64 accumulatedMilliseconds_ = 0;
    int hintsUsed_ = 0;
    bool sessionLoaded_ = false;
    bool sessionPaused_ = false;

    void resetSessionStatistics();
    void updateSessionClock();

    std::unique_ptr<sudoku8020::PuzzleSelector>
        selector_;

    QString puzzleId_;
    QString difficulty_;

    bool loadIdentifiedPuzzle(
        const QString& puzzle,
        const QString& id,
        const QString& difficulty
    );

    QString statusMessage_;

    bool move(sudoku8020::Direction direction);

    bool handleAction(
        sudoku8020::ActionResult result,
        bool wasCompleted
    );

    void publishBoard(bool wasCompleted);

    void setStatusMessage(
        const QString& message
    );
};
