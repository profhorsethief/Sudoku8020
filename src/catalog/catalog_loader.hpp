// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "puzzle_selector.hpp"

#include <QByteArray>
#include <QString>

#include <vector>

namespace sudoku8020 {

std::vector<PuzzleRecord> parsePuzzleCatalog(
    const QByteArray& data
);

std::vector<PuzzleRecord> loadPuzzleCatalog(
    const QString& path
);

} // namespace sudoku8020
