// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <optional>

namespace sudoku8020 {

struct PreferenceSnapshot {
    int opacityPercent = 55;

    bool photographicBackground = true;

    QString backgroundChoice =
        QStringLiteral("random");

    QString backgroundFile;

    bool highlightConflicts = true;
    bool highlightRelated = true;
    bool allowHints = true;
};

class PreferenceCodec {
public:
    static constexpr int SchemaVersion = 1;

    static QJsonObject encode(
        const PreferenceSnapshot& state
    );

    static std::optional<PreferenceSnapshot> decode(
        const QJsonObject& object,
        const QStringList& availableBackgrounds
    );
};

} // namespace sudoku8020
