// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "puzzle_selector.hpp"

#include <QJsonObject>

#include <optional>

namespace sudoku8020 {

class SelectorCodec {
public:
    static constexpr int SchemaVersion = 1;

    static QJsonObject encode(
        const PuzzleSelectorSnapshot& state
    );

    static std::optional<PuzzleSelectorSnapshot> decode(
        const QJsonObject& object
    );
};

} // namespace sudoku8020
