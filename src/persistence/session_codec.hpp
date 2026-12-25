// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "game.hpp"

#include <QJsonObject>
#include <QString>
#include <QtGlobal>

#include <optional>

namespace sudoku8020 {

struct SessionSnapshot {
    GameSnapshot game;

    QString puzzleId;
    QString difficulty;

    qint64 elapsedMilliseconds = 0;

    int hintsUsed = 0;
};

class SessionCodec {
public:
    static constexpr int SchemaVersion = 1;

    static constexpr qint64 MaxElapsedMilliseconds =
        10LL * 365 * 24 * 60 * 60 * 1000;

    static constexpr int MaxHints = 1000000;

    static QJsonObject encode(
        const SessionSnapshot& state
    );

    static std::optional<SessionSnapshot> decode(
        const QJsonObject& object
    );
};

} // namespace sudoku8020
