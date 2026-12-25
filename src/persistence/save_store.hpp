// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QJsonObject>
#include <QString>
#include <QtGlobal>

namespace sudoku8020 {

enum class SaveStatus {
    Loaded,
    Missing,
    Invalid,
    UnsupportedVersion,
    IoError
};

struct SaveReadResult {
    SaveStatus status = SaveStatus::Missing;
    QJsonObject payload;
    QString error;

    bool loaded() const noexcept {
        return status == SaveStatus::Loaded;
    }
};

class SaveStore {
public:
    static constexpr int FormatVersion = 1;

    static constexpr qint64 MaxPayloadBytes =
        5 * 1024 * 1024;

    static constexpr qint64 MaxFileBytes =
        8 * 1024 * 1024;

    static SaveReadResult read(
        const QString& path
    );

    static bool write(
        const QString& path,
        const QJsonObject& payload,
        QString* error = nullptr
    );
};

} // namespace sudoku8020
