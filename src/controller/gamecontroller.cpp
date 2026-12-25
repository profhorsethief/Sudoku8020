// SPDX-License-Identifier: GPL-3.0-or-later

#include "gamecontroller.hpp"
#include "candidates.hpp"
#include "catalog_loader.hpp"
#include "session_codec.hpp"
#include "selector_codec.hpp"
#include "completion_codec.hpp"

#include <exception>
#include <optional>
#include <utility>
#include <QDebug>

#include <QVariantMap>

using namespace sudoku8020;

namespace {

constexpr char PracticePuzzle[] =
    "530070000"
    "600195000"
    "098000060"
    "800060003"
    "400803001"
    "700020006"
    "060000280"
    "000419005"
    "000080079";

std::optional<Difficulty> difficultyFromName(
    const QString& name
) {
    const auto level = name.trimmed().toLower();

    if (level == QStringLiteral("easy"))
        return Difficulty::Easy;

    if (level == QStringLiteral("medium"))
        return Difficulty::Medium;

    if (level == QStringLiteral("hard"))
        return Difficulty::Hard;

    if (level == QStringLiteral("expert"))
        return Difficulty::Expert;

    return std::nullopt;
}

} // namespace

QString GameController::puzzleId() const
{
    return puzzleId_;
}

QString GameController::difficulty() const
{
    return difficulty_;
}

bool GameController::catalogReady() const
{
    return static_cast<bool>(selector_);
}

bool GameController::initializeCatalog()
{
    if (selector_) {
        return true;
    }

    try {
        auto records = loadPuzzleCatalog(
            QStringLiteral(":/puzzles/catalog.json")
        );

        auto candidate =
            std::make_unique<PuzzleSelector>(
                std::move(records)
            );

        if (candidate->size() != 290 ||
            candidate->count(Difficulty::Easy) != 80 ||
            candidate->count(Difficulty::Medium) != 80 ||
            candidate->count(Difficulty::Hard) != 80 ||
            candidate->count(Difficulty::Expert) != 50) {

            setStatusMessage(
                QStringLiteral("Unexpected catalog inventory")
            );

            return false;
        }

        selector_ = std::move(candidate);

        emit catalogChanged();

        qInfo() << "PUZZLE CATALOG READY"
                << selector_->size();

        return true;

    } catch (const std::exception& error) {
        qWarning() << "CATALOG ERROR" << error.what();

        setStatusMessage(
            QStringLiteral("Unable to load puzzle catalog")
        );

        return false;
    }
}

int GameController::puzzleCount(
    const QString& name
) const {
    const auto level = difficultyFromName(name);

    if (!selector_ || !level) {
        return 0;
    }

    return static_cast<int>(
        selector_->count(*level)
    );
}

int GameController::remainingPuzzles(
    const QString& name
) const {
    const auto level = difficultyFromName(name);

    if (!selector_ || !level) {
        return 0;
    }

    return static_cast<int>(
        selector_->remaining(*level)
    );
}

bool GameController::newGame(
    const QString& name
) {
    const auto level = difficultyFromName(name);

    if (!level) {
        setStatusMessage(
            QStringLiteral("Invalid difficulty")
        );

        return false;
    }

    if (!initializeCatalog()) {
        return false;
    }

    // Stage selection so a rejected puzzle does not
    // consume a position in the live selection queue.
    auto staged =
        std::make_unique<PuzzleSelector>(*selector_);

    const auto record = staged->next(*level);

    if (!record) {
        setStatusMessage(
            QStringLiteral("No puzzles available")
        );

        return false;
    }

    // Commit the staged queue before publishing signals.
    // Restore the previous queue if puzzle loading fails.
    selector_.swap(staged);

    if (!loadIdentifiedPuzzle(
            QString::fromStdString(record->puzzle),
            QString::fromStdString(record->id),
            name.trimmed().toLower())) {

        selector_.swap(staged);

        return false;
    }

    emit catalogChanged();

    qInfo() << "NEW GAME"
            << puzzleId_
            << difficulty_;

    return true;
}

GameController::GameController(QObject* parent)
    : QObject(parent)
{
    statisticsTicker_.setInterval(250);

    connect(
        &statisticsTicker_,
        &QTimer::timeout,
        this,
        &GameController::sessionStatisticsChanged
    );
}

QVariantList GameController::completionRecords() const
{
    QVariantList rows;
    for (const auto& entry : completionRecords_.entries()) {
        const auto& record = entry.second;
        QVariantMap row;
        row.insert("id", QString::fromStdString(entry.first));
        row.insert("difficulty", static_cast<int>(record.difficulty));
        row.insert("bestSeconds", static_cast<int>(record.bestMilliseconds / 1000));
        row.insert("bestHints", record.bestHints);
        row.insert("hintFreeSeconds", record.hintFreeMilliseconds
                   ? static_cast<int>(*record.hintFreeMilliseconds / 1000) : -1);
        rows.append(row);
    }
    return rows;
}

QJsonObject GameController::exportCompletionRecords() const
{
    return CompletionCodec::encode(completionRecords_);
}

std::optional<CompletionRecords> GameController::decodeCompletionRecords(
    const QJsonObject& object
) const
{
    if (!selector_)
        return std::nullopt;
    return CompletionCodec::decode(object, *selector_);
}

void GameController::installCompletionRecords(CompletionRecords records)
{
    completionRecords_ = std::move(records);
    // A completed v0.6.0 session has sufficient evidence for one record.
    // Incomplete sessions, practice and custom puzzles never create records.
    rememberCompletedPuzzle();
    emit completionRecordsChanged();
}

void GameController::rememberCompletedPuzzle()
{
    if (!completed() || !selector_)
        return;
    const auto difficulty = difficultyFromName(difficulty_);
    const auto id = puzzleId_.toStdString();
    const auto puzzle = selector_->find(id);
    if (!difficulty || !puzzle || puzzle->difficulty != *difficulty)
        return;
    if (completionRecords_.remember(id, *difficulty,
                                    accumulatedMilliseconds_, hintsUsed_)) {
        qInfo() << "COMPLETION RECORD UPDATED" << puzzleId_
                << accumulatedMilliseconds_ << hintsUsed_;
        emit completionRecordsChanged();
    }
}

QJsonObject GameController::exportSelection() const
{
    if (!selector_)
        return QJsonObject();

    return SelectorCodec::encode(
        selector_->snapshot()
    );
}

bool GameController::restoreSelection(
    const QJsonObject& object
)
{
    if (!selector_)
        return false;

    const auto state = SelectorCodec::decode(object);

    if (!state || !selector_->restore(*state))
        return false;

    emit catalogChanged();

    qInfo() << "PUZZLE SELECTION QUEUES RESTORED";

    return true;
}

QJsonObject GameController::exportSession() const
{
    auto game = game_.snapshot();

    if (!game)
        return QJsonObject();

    SessionSnapshot state;

    state.game = std::move(*game);
    state.puzzleId = puzzleId_;
    state.difficulty = difficulty_;
    state.hintsUsed = hintsUsed_;

    state.elapsedMilliseconds =
        accumulatedMilliseconds_;

    if (sessionClock_.isValid()) {
        state.elapsedMilliseconds +=
            sessionClock_.elapsed();
    }

    return SessionCodec::encode(state);
}

bool GameController::restoreSession(
    const QJsonObject& object
)
{
    const auto state = SessionCodec::decode(object);

    if (!state)
        return false;

    const auto level =
        difficultyFromName(state->difficulty);

    if (level) {
        if (!selector_ ||
            state->difficulty !=
                state->difficulty.trimmed().toLower())
            return false;

        const auto record = selector_->find(
            state->puzzleId.toStdString()
        );

        if (!record ||
            record->difficulty != *level ||
            record->puzzle != state->game.history.clues)
            return false;

    } else if (
        state->difficulty == QStringLiteral("practice")
    ) {
        if (state->puzzleId !=
                QStringLiteral("practice-demo") ||
            state->game.history.clues != PracticePuzzle)
            return false;

    } else if (
        state->difficulty == QStringLiteral("custom")
    ) {
        if (state->puzzleId != QStringLiteral("custom"))
            return false;

    } else {
        return false;
    }

    // Native restoration validates every board snapshot
    // and the original puzzle before replacing the game.
    if (!game_.restore(state->game))
        return false;

    statisticsTicker_.stop();
    sessionClock_.invalidate();

    puzzleId_ = state->puzzleId;
    difficulty_ = state->difficulty;

    accumulatedMilliseconds_ =
        state->elapsedMilliseconds;

    hintsUsed_ = state->hintsUsed;

    sessionLoaded_ = true;

    // Preserve the caller's existing pause state.
    updateSessionClock();

    emit puzzleIdentityChanged();
    emit selectionChanged();
    emit modeChanged();
    emit preferencesChanged();

    setStatusMessage(
        completed()
            ? QStringLiteral("Puzzle complete!")
            : QStringLiteral("Saved game restored")
    );

    // Restoring an already-completed puzzle is not
    // a new completion event.
    emit boardChanged();

    qInfo() << "SESSION RESTORED"
            << puzzleId_
            << difficulty_
            << elapsedSeconds()
            << hintsUsed_;

    return true;
}

int GameController::elapsedSeconds() const
{
    qint64 milliseconds = accumulatedMilliseconds_;

    if (sessionClock_.isValid()) {
        milliseconds += sessionClock_.elapsed();
    }

    return static_cast<int>(milliseconds / 1000);
}

int GameController::hintsUsed() const
{
    return hintsUsed_;
}

bool GameController::timerRunning() const
{
    return sessionClock_.isValid();
}

void GameController::updateSessionClock()
{
    const bool shouldRun =
        sessionLoaded_ &&
        !sessionPaused_ &&
        !completed();

    if (shouldRun && !sessionClock_.isValid()) {
        sessionClock_.start();
        statisticsTicker_.start();

    } else if (!shouldRun && sessionClock_.isValid()) {
        accumulatedMilliseconds_ +=
            sessionClock_.elapsed();

        sessionClock_.invalidate();
        statisticsTicker_.stop();
    }

    emit sessionStatisticsChanged();
}

void GameController::setSessionPaused(bool paused)
{
    if (sessionPaused_ == paused) {
        return;
    }

    sessionPaused_ = paused;
    updateSessionClock();
}

void GameController::resetSessionStatistics()
{
    statisticsTicker_.stop();
    sessionClock_.invalidate();

    accumulatedMilliseconds_ = 0;
    hintsUsed_ = 0;
    sessionLoaded_ = true;

    updateSessionClock();
}

QVariantList GameController::cells() const
{
    QVariantList result;

    const auto& board = game_.board();

    const auto validation = validate(board);

    result.reserve(
        static_cast<int>(CellCount)
    );

    for (std::size_t i = 0;
         i < CellCount;
         ++i) {

        const auto& cell = board.cell(i);

        QVariantList notes;

        for (int digit = 1;
             digit <= 9;
             ++digit) {

            if (containsDigit(cell.notes, digit)) {
                notes.append(digit);
            }
        }

        QVariantMap item;

        item.insert(
            QStringLiteral("index"),
            static_cast<int>(i)
        );

        item.insert(
            QStringLiteral("row"),
            static_cast<int>(Board::rowOf(i))
        );

        item.insert(
            QStringLiteral("column"),
            static_cast<int>(Board::columnOf(i))
        );

        item.insert(
            QStringLiteral("box"),
            static_cast<int>(Board::boxOf(i))
        );

        item.insert(
            QStringLiteral("value"),
            static_cast<int>(cell.value)
        );

        item.insert(
            QStringLiteral("fixed"),
            cell.fixed()
        );

        item.insert(
            QStringLiteral("notes"),
            notes
        );

        item.insert(
            QStringLiteral("conflict"),
            validation.hasConflict(i)
        );

        result.append(item);
    }

    return result;
}

int GameController::selected() const
{
    return static_cast<int>(game_.selected());
}

bool GameController::pencilMode() const
{
    return game_.mode() == InputMode::Pencil;
}

bool GameController::completed() const
{
    return game_.status() == GameStatus::Completed;
}

bool GameController::canUndo() const
{
    return game_.canUndo();
}

bool GameController::canRedo() const
{
    return game_.canRedo();
}

bool GameController::autoRemoveNotes() const
{
    return game_.autoRemoveNotes();
}

void GameController::setAutoRemoveNotes(
    bool enabled
)
{
    if (enabled == game_.autoRemoveNotes()) {
        return;
    }

    game_.setAutoRemoveNotes(enabled);

    emit preferencesChanged();
}

QString GameController::statusMessage() const
{
    return statusMessage_;
}

void GameController::setStatusMessage(
    const QString& message
)
{
    if (message == statusMessage_) {
        return;
    }

    statusMessage_ = message;

    emit statusMessageChanged();
}

bool GameController::loadPuzzle(
    const QString& puzzle
)
{
    return loadIdentifiedPuzzle(
        puzzle,
        QStringLiteral("custom"),
        QStringLiteral("custom")
    );
}

bool GameController::loadIdentifiedPuzzle(
    const QString& puzzle,
    const QString& id,
    const QString& difficulty
)
{
    const auto status =
        game_.load(puzzle.toStdString());

    if (status != SolveStatus::Unique) {

        switch (status) {
        case SolveStatus::Invalid:
            setStatusMessage(
                QStringLiteral("Invalid puzzle")
            );
            break;

        case SolveStatus::Unsolvable:
            setStatusMessage(
                QStringLiteral("Unsolvable puzzle")
            );
            break;

        case SolveStatus::Multiple:
            setStatusMessage(
                QStringLiteral("Ambiguous puzzle")
            );
            break;

        default:
            break;
        }

        return false;
    }

    puzzleId_ = id;
    difficulty_ = difficulty;

    resetSessionStatistics();

    emit puzzleIdentityChanged();

    setStatusMessage(
        completed()
            ? QStringLiteral("Puzzle complete!")
            : QStringLiteral("New puzzle")
    );

    emit selectionChanged();
    emit modeChanged();

    publishBoard(false);

    return true;
}

bool GameController::loadDemo()
{
    return loadIdentifiedPuzzle(
        QString::fromLatin1(PracticePuzzle),
        QStringLiteral("practice-demo"),
        QStringLiteral("practice")
    );
}

bool GameController::selectCell(int index)
{
    if (index < 0
        || index >= static_cast<int>(CellCount)) {
        return false;
    }

    if (!game_.select(
            static_cast<std::size_t>(index))) {
        return false;
    }

    emit selectionChanged();

    return true;
}

bool GameController::move(Direction direction)
{
    if (!game_.move(direction)) {
        return false;
    }

    emit selectionChanged();

    return true;
}

bool GameController::moveUp()
{
    return move(Direction::Up);
}

bool GameController::moveDown()
{
    return move(Direction::Down);
}

bool GameController::moveLeft()
{
    return move(Direction::Left);
}

bool GameController::moveRight()
{
    return move(Direction::Right);
}

void GameController::toggleMode()
{
    game_.toggleMode();

    emit modeChanged();

    setStatusMessage(
        pencilMode()
            ? QStringLiteral("Pencil mode")
            : QStringLiteral("Number mode")
    );
}

void GameController::publishBoard(
    bool wasCompleted
)
{
    updateSessionClock();

    if (completed() && !wasCompleted)
        rememberCompletedPuzzle();

    emit boardChanged();

    if (completed() && !wasCompleted) {

        setStatusMessage(
            QStringLiteral("Puzzle complete!")
        );

        emit puzzleCompleted();
    }
}

bool GameController::handleAction(
    ActionResult result,
    bool wasCompleted
)
{
    switch (result) {

    case ActionResult::Applied:

        setStatusMessage(QString());

        publishBoard(wasCompleted);

        return true;

    case ActionResult::Unchanged:

        return false;

    case ActionResult::Rejected:

        setStatusMessage(
            QStringLiteral("Move not allowed")
        );

        return false;

    case ActionResult::NoPuzzle:

        setStatusMessage(
            QStringLiteral("No active puzzle")
        );

        return false;

    case ActionResult::Completed:

        setStatusMessage(
            QStringLiteral("Puzzle complete!")
        );

        return false;
    }

    return false;
}

bool GameController::enterDigit(int digit)
{
    const bool wasCompleted = completed();

    return handleAction(
        game_.enterDigit(digit),
        wasCompleted
    );
}

bool GameController::clearCell()
{
    const bool wasCompleted = completed();

    return handleAction(
        game_.clearSelected(),
        wasCompleted
    );
}

bool GameController::hint()
{
    const bool wasCompleted = completed();
    const auto result = game_.hint();

    if (result == ActionResult::Applied) {
        ++hintsUsed_;
        emit sessionStatisticsChanged();
    }

    return handleAction(
        result,
        wasCompleted
    );
}

bool GameController::undo()
{
    const bool wasCompleted = completed();

    if (!game_.undo()) {
        return false;
    }

    setStatusMessage(
        QStringLiteral("Undo")
    );

    publishBoard(wasCompleted);

    return true;
}

bool GameController::redo()
{
    const bool wasCompleted = completed();

    if (!game_.redo()) {
        return false;
    }

    setStatusMessage(
        QStringLiteral("Redo")
    );

    publishBoard(wasCompleted);

    return true;
}

bool GameController::reset()
{
    const bool wasCompleted = completed();

    if (!game_.reset()) {
        return false;
    }

    resetSessionStatistics();

    setStatusMessage(
        QStringLiteral("Puzzle reset")
    );

    publishBoard(wasCompleted);

    return true;
}
