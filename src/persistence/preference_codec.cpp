// SPDX-License-Identifier: GPL-3.0-or-later

#include "preference_codec.hpp"

#include <QJsonValue>

namespace sudoku8020 {

QJsonObject PreferenceCodec::encode(
    const PreferenceSnapshot& state
)
{
    QJsonObject object;

    object.insert("schema", SchemaVersion);

    object.insert(
        "opacityPercent",
        state.opacityPercent
    );

    object.insert(
        "photographicBackground",
        state.photographicBackground
    );

    object.insert(
        "backgroundChoice",
        state.backgroundChoice
    );

    object.insert(
        "backgroundFile",
        state.backgroundFile
    );

    object.insert(
        "highlightConflicts",
        state.highlightConflicts
    );

    object.insert(
        "highlightRelated",
        state.highlightRelated
    );

    object.insert("allowHints", state.allowHints);

    return object;
}

std::optional<PreferenceSnapshot>
PreferenceCodec::decode(
    const QJsonObject& object,
    const QStringList& availableBackgrounds
)
{
    const QJsonValue schema =
        object.value("schema");

    if (!schema.isDouble() ||
        schema.toDouble() != SchemaVersion)
        return std::nullopt;

    const QJsonValue opacityValue =
        object.value("opacityPercent");

    const int opacity =
        opacityValue.toInt(-1);

    if (!opacityValue.isDouble() ||
        opacityValue.toDouble() != opacity ||
        opacity < 30 ||
        opacity > 100 ||
        opacity % 5 != 0)
        return std::nullopt;

    if (!object.value("photographicBackground").isBool() ||
        !object.value("highlightConflicts").isBool() ||
        !object.value("highlightRelated").isBool() ||
        !object.value("allowHints").isBool())
        return std::nullopt;

    if (!object.value("backgroundChoice").isString() ||
        !object.value("backgroundFile").isString())
        return std::nullopt;

    PreferenceSnapshot state;

    state.opacityPercent = opacity;

    state.photographicBackground =
        object.value("photographicBackground")
            .toBool();

    state.backgroundChoice =
        object.value("backgroundChoice")
            .toString();

    state.backgroundFile =
        object.value("backgroundFile").toString();

    state.highlightConflicts =
        object.value("highlightConflicts").toBool();

    state.highlightRelated =
        object.value("highlightRelated").toBool();

    state.allowHints =
        object.value("allowHints").toBool();

    if (state.backgroundFile.isEmpty() ||
        !availableBackgrounds.contains(
            state.backgroundFile
        ))
        return std::nullopt;

    if (state.backgroundChoice !=
            QStringLiteral("random")) {

        if (!availableBackgrounds.contains(
                state.backgroundChoice
            ) ||
            state.backgroundChoice !=
                state.backgroundFile)
            return std::nullopt;
    }

    return state;
}

} // namespace sudoku8020
