// SPDX-License-Identifier: GPL-3.0-or-later

#include "selector_codec.hpp"

#include <QJsonArray>
#include <QJsonValue>
#include <QString>

namespace sudoku8020 {

namespace {

const char* const Names[] = {
    "easy",
    "medium",
    "hard",
    "expert"
};

bool validId(const QJsonValue& value)
{
    return value.isString() &&
        !value.toString().isEmpty() &&
        value.toString().size() <= 128;
}

} // namespace

QJsonObject SelectorCodec::encode(
    const PuzzleSelectorSnapshot& state
)
{
    QJsonObject queues;

    for (std::size_t i = 0; i < state.size(); ++i) {
        const auto& saved = state[i];

        QJsonArray order;

        for (const auto& id : saved.order)
            order.append(QString::fromStdString(id));

        QJsonObject queue;

        queue.insert("order", order);

        queue.insert(
            "cursor",
            static_cast<int>(saved.cursor)
        );

        if (saved.last) {
            queue.insert(
                "last",
                QString::fromStdString(*saved.last)
            );
        } else {
            queue.insert(
                "last",
                QJsonValue(QJsonValue::Null)
            );
        }

        queues.insert(
            QString::fromLatin1(Names[i]),
            queue
        );
    }

    QJsonObject result;

    result.insert("schema", SchemaVersion);
    result.insert("queues", queues);

    return result;
}

std::optional<PuzzleSelectorSnapshot>
SelectorCodec::decode(
    const QJsonObject& object
)
{
    const QJsonValue schema =
        object.value("schema");

    if (!schema.isDouble() ||
        schema.toDouble() != SchemaVersion)
        return std::nullopt;

    if (!object.value("queues").isObject())
        return std::nullopt;

    const QJsonObject queues =
        object.value("queues").toObject();

    if (queues.size() != 4)
        return std::nullopt;

    PuzzleSelectorSnapshot result;

    for (std::size_t i = 0; i < result.size(); ++i) {
        const QJsonValue value =
            queues.value(
                QString::fromLatin1(Names[i])
            );

        if (!value.isObject())
            return std::nullopt;

        const QJsonObject queue = value.toObject();

        if (!queue.value("order").isArray())
            return std::nullopt;

        const QJsonArray order =
            queue.value("order").toArray();

        if (order.size() > 290)
            return std::nullopt;

        const QJsonValue cursorValue =
            queue.value("cursor");

        const int cursor =
            cursorValue.toInt(-1);

        if (!cursorValue.isDouble() ||
            cursor < 0 ||
            cursor > order.size() ||
            cursorValue.toDouble() != cursor)
            return std::nullopt;

        auto& state = result[i];

        state.cursor =
            static_cast<std::size_t>(cursor);

        for (const auto id : order) {
            if (!validId(id))
                return std::nullopt;

            state.order.push_back(
                id.toString().toStdString()
            );
        }

        const QJsonValue last =
            queue.value("last");

        if (!last.isNull()) {
            if (!validId(last))
                return std::nullopt;

            state.last =
                last.toString().toStdString();
        }
    }

    return result;
}

} // namespace sudoku8020
