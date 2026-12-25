// SPDX-License-Identifier: GPL-3.0-or-later

#include "session_codec.hpp"

#include <QJsonArray>
#include <QJsonValue>

#include <cmath>
#include <utility>

namespace sudoku8020 {

namespace {

bool integer(
    const QJsonValue& value,
    qint64 minimum,
    qint64 maximum,
    qint64& result
)
{
    if (!value.isDouble())
        return false;

    const double number = value.toDouble();

    if (!std::isfinite(number) ||
        std::floor(number) != number ||
        number < static_cast<double>(minimum) ||
        number > static_cast<double>(maximum))
        return false;

    result = static_cast<qint64>(number);

    return true;
}

bool digits(
    const QJsonValue& value,
    std::string& result
)
{
    if (!value.isString())
        return false;

    const QString text = value.toString();

    if (text.size() != static_cast<int>(CellCount))
        return false;

    for (const QChar ch : text) {
        if (ch < QLatin1Char('0') ||
            ch > QLatin1Char('9'))
            return false;
    }

    result = text.toStdString();

    return true;
}

QJsonObject encodeBoard(
    const BoardSnapshot& board
)
{
    QJsonArray notes;

    for (const auto mask : board.notes)
        notes.append(static_cast<int>(mask));

    QJsonObject object;

    object.insert(
        "values",
        QString::fromStdString(board.values)
    );

    object.insert("notes", notes);

    return object;
}

bool decodeBoard(
    const QJsonValue& value,
    BoardSnapshot& result
)
{
    if (!value.isObject())
        return false;

    const QJsonObject object = value.toObject();

    BoardSnapshot candidate;

    if (!digits(
            object.value("values"),
            candidate.values))
        return false;

    if (!object.value("notes").isArray())
        return false;

    const QJsonArray notes =
        object.value("notes").toArray();

    if (notes.size() != static_cast<int>(CellCount))
        return false;

    for (int i = 0; i < notes.size(); ++i) {
        qint64 mask = 0;

        if (!integer(
                notes.at(i),
                0,
                AllNotes,
                mask))
            return false;

        candidate.notes[static_cast<std::size_t>(i)] =
            static_cast<NoteMask>(mask);
    }

    result = std::move(candidate);

    return true;
}

QJsonArray encodeHistory(
    const std::vector<BoardSnapshot>& history
)
{
    QJsonArray array;

    for (const auto& board : history)
        array.append(encodeBoard(board));

    return array;
}

bool decodeHistory(
    const QJsonArray& array,
    std::vector<BoardSnapshot>& result
)
{
    result.reserve(
        static_cast<std::size_t>(array.size())
    );

    for (const auto value : array) {
        BoardSnapshot board;

        if (!decodeBoard(value, board))
            return false;

        result.push_back(std::move(board));
    }

    return true;
}

} // namespace

QJsonObject SessionCodec::encode(
    const SessionSnapshot& state
)
{
    QJsonObject game;

    game.insert(
        "clues",
        QString::fromStdString(
            state.game.history.clues
        )
    );

    game.insert(
        "current",
        encodeBoard(state.game.history.current)
    );

    game.insert(
        "undo",
        encodeHistory(state.game.history.undo)
    );

    game.insert(
        "redo",
        encodeHistory(state.game.history.redo)
    );

    game.insert(
        "selected",
        static_cast<int>(state.game.selected)
    );

    game.insert(
        "mode",
        state.game.mode == InputMode::Pencil
            ? QStringLiteral("pencil")
            : QStringLiteral("number")
    );

    game.insert(
        "autoRemoveNotes",
        state.game.autoRemoveNotes
    );

    QJsonObject object;

    object.insert("schema", SchemaVersion);
    object.insert("puzzleId", state.puzzleId);
    object.insert("difficulty", state.difficulty);

    object.insert(
        "elapsedMilliseconds",
        static_cast<double>(
            state.elapsedMilliseconds
        )
    );

    object.insert("hintsUsed", state.hintsUsed);
    object.insert("game", game);

    return object;
}

std::optional<SessionSnapshot> SessionCodec::decode(
    const QJsonObject& object
)
{
    qint64 schema = 0;

    if (!integer(
            object.value("schema"),
            SchemaVersion,
            SchemaVersion,
            schema))
        return std::nullopt;

    SessionSnapshot state;

    if (!object.value("puzzleId").isString() ||
        !object.value("difficulty").isString())
        return std::nullopt;

    state.puzzleId =
        object.value("puzzleId").toString();

    state.difficulty =
        object.value("difficulty").toString();

    if (state.puzzleId.isEmpty() ||
        state.puzzleId.size() > 128 ||
        state.difficulty.isEmpty() ||
        state.difficulty.size() > 16)
        return std::nullopt;

    if (!integer(
            object.value("elapsedMilliseconds"),
            0,
            MaxElapsedMilliseconds,
            state.elapsedMilliseconds))
        return std::nullopt;

    qint64 hints = 0;

    if (!integer(
            object.value("hintsUsed"),
            0,
            MaxHints,
            hints))
        return std::nullopt;

    state.hintsUsed = static_cast<int>(hints);

    if (!object.value("game").isObject())
        return std::nullopt;

    const QJsonObject game =
        object.value("game").toObject();

    if (!digits(
            game.value("clues"),
            state.game.history.clues))
        return std::nullopt;

    if (!decodeBoard(
            game.value("current"),
            state.game.history.current))
        return std::nullopt;

    if (!game.value("undo").isArray() ||
        !game.value("redo").isArray())
        return std::nullopt;

    const QJsonArray undo =
        game.value("undo").toArray();

    const QJsonArray redo =
        game.value("redo").toArray();

    const auto limit = History::DefaultLimit;

    if (static_cast<std::size_t>(undo.size()) > limit ||
        static_cast<std::size_t>(redo.size()) >
            limit - static_cast<std::size_t>(undo.size()))
        return std::nullopt;

    if (!decodeHistory(undo, state.game.history.undo) ||
        !decodeHistory(redo, state.game.history.redo))
        return std::nullopt;

    qint64 selected = 0;

    if (!integer(
            game.value("selected"),
            0,
            CellCount - 1,
            selected))
        return std::nullopt;

    state.game.selected =
        static_cast<std::size_t>(selected);

    const QString mode =
        game.value("mode").toString();

    if (mode == QStringLiteral("number")) {
        state.game.mode = InputMode::Number;
    } else if (mode == QStringLiteral("pencil")) {
        state.game.mode = InputMode::Pencil;
    } else {
        return std::nullopt;
    }

    if (!game.value("autoRemoveNotes").isBool())
        return std::nullopt;

    state.game.autoRemoveNotes =
        game.value("autoRemoveNotes").toBool();

    return state;
}

} // namespace sudoku8020
