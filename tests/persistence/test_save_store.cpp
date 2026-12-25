// SPDX-License-Identifier: GPL-3.0-or-later

#include "save_store.hpp"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>

#include <cstdlib>
#include <iostream>

using namespace sudoku8020;

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const char* label)
{
    if (condition) {
        ++passed;
        std::cout << "PASS: " << label << '\n';
    } else {
        ++failed;
        std::cout << "FAIL: " << label << '\n';
    }
}

QByteArray readRaw(const QString& path)
{
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly))
        return {};

    return file.readAll();
}

bool writeRaw(
    const QString& path,
    const QByteArray& bytes
)
{
    QFile file(path);

    if (!file.open(
            QIODevice::WriteOnly |
            QIODevice::Truncate))
        return false;

    return file.write(bytes) == bytes.size()
        && file.flush();
}

bool writeEnvelope(
    const QString& path,
    const QJsonObject& envelope
)
{
    return writeRaw(
        path,
        QJsonDocument(envelope).toJson(
            QJsonDocument::Compact
        )
    );
}

QByteArray digest(const QByteArray& bytes)
{
    return QCryptographicHash::hash(
        bytes,
        QCryptographicHash::Sha256
    ).toHex();
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    QTemporaryDir temporary;

    if (!temporary.isValid()) {
        std::cerr << "Temporary directory failed\n";
        return EXIT_FAILURE;
    }

    const QString path =
        temporary.path() + "/nested/session.json";

    const QString damaged =
        temporary.path() + "/damaged.json";

    check(
        SaveStore::read(path).status ==
            SaveStatus::Missing,
        "Missing save distinguished from corruption"
    );

    check(
        !SaveStore::write(path, QJsonObject()),
        "Reject empty payload"
    );

    check(
        !QFileInfo::exists(path),
        "Rejected save creates no file"
    );

    QJsonObject preferences;
    preferences.insert("opacity", 55);
    preferences.insert("photograph", true);

    QJsonArray notes;
    notes.append(1);
    notes.append(3);
    notes.append(9);

    QJsonObject payload;
    payload.insert("puzzleId", QStringLiteral("classic-1"));
    payload.insert("elapsedSeconds", 143);
    payload.insert("hintsUsed", 2);
    payload.insert("notes", notes);
    payload.insert("preferences", preferences);

    QString error;

    check(
        SaveStore::write(path, payload, &error),
        "Write first save"
    );

    check(
        error.isEmpty(),
        "Successful write has no error"
    );

    check(
        QFileInfo::exists(path),
        "Save directory and file created"
    );

    const SaveReadResult first =
        SaveStore::read(path);

    check(
        first.loaded(),
        "Read saved game"
    );

    check(
        first.payload == payload,
        "Exact nested JSON round trip"
    );

    check(
        first.error.isEmpty(),
        "Successful read has no error"
    );

    const QByteArray original = readRaw(path);

    const QJsonObject envelope =
        QJsonDocument::fromJson(original).object();

    const QByteArray decoded =
        QByteArray::fromBase64(
            envelope.value("payload")
                .toString().toLatin1()
        );

    check(
        envelope.value("version").toInt() == 1,
        "Save envelope version"
    );

    check(
        envelope.value("sha256").toString()
            .toLatin1() == digest(decoded),
        "Independent SHA256 verification"
    );

    QJsonObject replacement = payload;
    replacement.insert("elapsedSeconds", 321);

    check(
        SaveStore::write(path, replacement),
        "Atomically replace previous save"
    );

    check(
        SaveStore::read(path).payload == replacement,
        "Read latest committed save"
    );

    const QByteArray accepted = readRaw(path);

    check(
        !SaveStore::write(path, QJsonObject()),
        "Reject invalid replacement"
    );

    check(
        readRaw(path) == accepted,
        "Rejected replacement preserves previous bytes"
    );

    const QStringList files =
        QDir(QFileInfo(path).absolutePath())
            .entryList(
                QDir::Files | QDir::Hidden |
                QDir::NoDotAndDotDot
            );

    check(
        files.size() == 1 &&
        files.contains(QStringLiteral("session.json")),
        "No abandoned temporary files after commit"
    );

    check(
        !SaveStore::write(
            temporary.path(),
            payload
        ),
        "Reject directory as save destination"
    );

    check(
        SaveStore::read(temporary.path()).status ==
            SaveStatus::IoError,
        "Directory is not mistaken for a save file"
    );

    QJsonObject altered = envelope;
    altered.insert("version", 99);

    check(
        writeEnvelope(damaged, altered) &&
        SaveStore::read(damaged).status ==
            SaveStatus::UnsupportedVersion,
        "Recognize future save format"
    );

    altered = envelope;
    altered.insert("version", 1.5);

    check(
        writeEnvelope(damaged, altered) &&
        SaveStore::read(damaged).status ==
            SaveStatus::Invalid,
        "Reject fractional format version"
    );

    altered = envelope;
    altered.insert("format", QStringLiteral("wrong"));

    check(
        writeEnvelope(damaged, altered) &&
        SaveStore::read(damaged).status ==
            SaveStatus::Invalid,
        "Reject unrelated file format"
    );

    altered = envelope;
    altered.insert(
        "payload",
        QString::fromLatin1(
            QByteArray("{\"changed\":true}").toBase64()
        )
    );

    check(
        writeEnvelope(damaged, altered) &&
        SaveStore::read(damaged).status ==
            SaveStatus::Invalid,
        "Detect modified payload checksum"
    );

    altered = envelope;
    altered.insert(
        "payload",
        QStringLiteral("%%%INVALID%%%")
    );

    check(
        writeEnvelope(damaged, altered) &&
        SaveStore::read(damaged).status ==
            SaveStatus::Invalid,
        "Reject noncanonical Base64"
    );

    altered = envelope;
    altered.remove("sha256");

    check(
        writeEnvelope(damaged, altered) &&
        SaveStore::read(damaged).status ==
            SaveStatus::Invalid,
        "Reject missing checksum"
    );

    altered = envelope;

    const QByteArray invalidJson("not-valid-json");

    altered.insert(
        "payload",
        QString::fromLatin1(invalidJson.toBase64())
    );

    altered.insert(
        "sha256",
        QString::fromLatin1(digest(invalidJson))
    );

    check(
        writeEnvelope(damaged, altered) &&
        SaveStore::read(damaged).status ==
            SaveStatus::Invalid,
        "Reject invalid JSON despite matching checksum"
    );

    check(
        writeRaw(damaged, "{\"format\":") &&
        SaveStore::read(damaged).status ==
            SaveStatus::Invalid,
        "Reject truncated save file"
    );

    check(
        writeRaw(damaged, "[]") &&
        SaveStore::read(damaged).status ==
            SaveStatus::Invalid,
        "Reject non-object envelope"
    );

    check(
        writeRaw(damaged, QByteArray()) &&
        SaveStore::read(damaged).status ==
            SaveStatus::Invalid,
        "Reject empty save file"
    );

    check(
        writeRaw(
            damaged,
            QByteArray(SaveStore::MaxFileBytes + 1, 'x')
        ) &&
        SaveStore::read(damaged).status ==
            SaveStatus::Invalid,
        "Reject oversized save file"
    );

    QJsonObject oversized;
    oversized.insert(
        "data",
        QString(
            SaveStore::MaxPayloadBytes + 1,
            QLatin1Char('x')
        )
    );

    check(
        !SaveStore::write(path, oversized),
        "Reject oversized save payload"
    );

    check(
        readRaw(path) == accepted,
        "Oversized replacement preserves accepted save"
    );

    check(
        SaveStore::read(path).payload == replacement,
        "Accepted save remains recoverable"
    );

    std::cout
        << "\n=== SAVE STORAGE TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n'
        << "Maximum file bytes: "
        << SaveStore::MaxFileBytes << '\n'
        << "Maximum payload bytes: "
        << SaveStore::MaxPayloadBytes << '\n'
        << '\n';

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
