// SPDX-License-Identifier: GPL-3.0-or-later

#include "save_store.hpp"

#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QSaveFile>

#include <cmath>
#include <limits>

namespace sudoku8020 {

namespace {

const QString FormatName =
    QStringLiteral("sudoku8020-save");

QByteArray digest(const QByteArray& data)
{
    return QCryptographicHash::hash(
        data,
        QCryptographicHash::Sha256
    ).toHex();
}

SaveReadResult failure(
    SaveStatus status,
    const QString& message
)
{
    return {status, QJsonObject(), message};
}

bool writeFailure(
    QString* error,
    const QString& message
)
{
    if (error)
        *error = message;

    return false;
}

} // namespace

SaveReadResult SaveStore::read(
    const QString& path
)
{
    if (path.isEmpty()) {
        return failure(
            SaveStatus::IoError,
            QStringLiteral("Empty save path")
        );
    }

    const QFileInfo info(path);

    if (!info.exists()) {
        return failure(
            SaveStatus::Missing,
            QStringLiteral("No saved game")
        );
    }

    if (!info.isFile()) {
        return failure(
            SaveStatus::IoError,
            QStringLiteral("Save path is not a file")
        );
    }

    QFile file(path);

    if (!file.open(QIODevice::ReadOnly)) {
        return failure(
            SaveStatus::IoError,
            file.errorString()
        );
    }

    if (file.size() > MaxFileBytes) {
        return failure(
            SaveStatus::Invalid,
            QStringLiteral("Save file exceeds size limit")
        );
    }

    const QByteArray bytes =
        file.read(MaxFileBytes + 1);

    if (file.error() != QFileDevice::NoError) {
        return failure(
            SaveStatus::IoError,
            file.errorString()
        );
    }

    if (bytes.isEmpty() ||
        bytes.size() > MaxFileBytes) {
        return failure(
            SaveStatus::Invalid,
            QStringLiteral("Invalid save file size")
        );
    }

    QJsonParseError parseError;

    const QJsonDocument document =
        QJsonDocument::fromJson(
            bytes,
            &parseError
        );

    if (parseError.error != QJsonParseError::NoError ||
        !document.isObject()) {
        return failure(
            SaveStatus::Invalid,
            QStringLiteral("Invalid save envelope")
        );
    }

    const QJsonObject envelope = document.object();

    if (envelope.value("format").toString() !=
        FormatName) {
        return failure(
            SaveStatus::Invalid,
            QStringLiteral("Unrecognized save format")
        );
    }

    const QJsonValue version =
        envelope.value("version");

    const double number = version.toDouble(-1);

    if (!version.isDouble() ||
        number < 1 ||
        number > std::numeric_limits<int>::max() ||
        std::floor(number) != number) {
        return failure(
            SaveStatus::Invalid,
            QStringLiteral("Invalid save format version")
        );
    }

    if (number != FormatVersion) {
        return failure(
            SaveStatus::UnsupportedVersion,
            QStringLiteral("Unsupported save format version")
        );
    }

    if (!envelope.value("payload").isString() ||
        !envelope.value("sha256").isString()) {
        return failure(
            SaveStatus::Invalid,
            QStringLiteral("Missing save payload or checksum")
        );
    }

    const QByteArray encoded =
        envelope.value("payload")
            .toString().toLatin1();

    const QByteArray payload =
        QByteArray::fromBase64(encoded);

    // Enforce canonical Base64 independently of
    // the permissive decoder in older Qt versions.
    if (payload.isEmpty() ||
        payload.size() > MaxPayloadBytes ||
        payload.toBase64() != encoded) {
        return failure(
            SaveStatus::Invalid,
            QStringLiteral("Invalid save payload encoding")
        );
    }

    const QByteArray expected =
        envelope.value("sha256")
            .toString().toLatin1();

    if (expected != digest(payload)) {
        return failure(
            SaveStatus::Invalid,
            QStringLiteral("Save checksum mismatch")
        );
    }

    const QJsonDocument contents =
        QJsonDocument::fromJson(
            payload,
            &parseError
        );

    if (parseError.error != QJsonParseError::NoError ||
        !contents.isObject() ||
        contents.object().isEmpty()) {
        return failure(
            SaveStatus::Invalid,
            QStringLiteral("Invalid save payload")
        );
    }

    return {
        SaveStatus::Loaded,
        contents.object(),
        QString()
    };
}

bool SaveStore::write(
    const QString& path,
    const QJsonObject& payload,
    QString* error
)
{
    if (error)
        error->clear();

    if (path.isEmpty() || payload.isEmpty()) {
        return writeFailure(
            error,
            QStringLiteral("Empty save path or payload")
        );
    }

    const QByteArray serialized =
        QJsonDocument(payload).toJson(
            QJsonDocument::Compact
        );

    if (serialized.size() > MaxPayloadBytes) {
        return writeFailure(
            error,
            QStringLiteral("Save payload exceeds size limit")
        );
    }

    QJsonObject envelope;

    envelope.insert("format", FormatName);
    envelope.insert("version", FormatVersion);

    envelope.insert(
        "payload",
        QString::fromLatin1(serialized.toBase64())
    );

    envelope.insert(
        "sha256",
        QString::fromLatin1(digest(serialized))
    );

    const QByteArray bytes =
        QJsonDocument(envelope).toJson(
            QJsonDocument::Compact
        );

    if (bytes.size() > MaxFileBytes) {
        return writeFailure(
            error,
            QStringLiteral("Save envelope exceeds size limit")
        );
    }

    const QString directory =
        QFileInfo(path).absolutePath();

    if (!QDir().mkpath(directory)) {
        return writeFailure(
            error,
            QStringLiteral("Unable to create save directory")
        );
    }

    QSaveFile file(path);

    // Never fall back to overwriting the live file.
    file.setDirectWriteFallback(false);

    if (!file.open(QIODevice::WriteOnly)) {
        return writeFailure(
            error,
            file.errorString()
        );
    }

    if (file.write(bytes) != bytes.size()) {
        const QString message = file.errorString();

        file.cancelWriting();

        return writeFailure(error, message);
    }

    if (!file.commit()) {
        return writeFailure(
            error,
            file.errorString()
        );
    }

    return true;
}

} // namespace sudoku8020
