// SPDX-License-Identifier: GPL-3.0-or-later

#include "gamecontroller.hpp"
#include "save_store.hpp"
#include "session_codec.hpp"
#include "selector_codec.hpp"
#include "preference_codec.hpp"

#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QQuickItem>
#include <QJSValue>
#include <QVariant>
#include <QJsonObject>
#include <QStandardPaths>
#include <QLockFile>
#include <QFileInfo>
#include <QFile>
#include <QDateTime>
#include <QDir>
#include <QTimer>
#include <QUrl>
#include <QDebug>

#include <cstdlib>
#include <cmath>
#include <csignal>
#include <memory>
#include <utility>

using namespace sudoku8020;

namespace {

volatile std::sig_atomic_t shutdownRequested = 0;

void shutdownHandler(int)
{
    shutdownRequested = 1;
}

bool futureSchema(const QJsonObject& object)
{
    const QJsonValue schema = object.value("schema");

    const double version = schema.toDouble(-1);

    return schema.isDouble() &&
        std::isfinite(version) &&
        version > 1 &&
        std::floor(version) == version;
}

bool futureBundle(const QJsonObject& bundle)
{
    return futureSchema(bundle) ||
        futureSchema(bundle.value("session").toObject()) ||
        futureSchema(bundle.value("selection").toObject()) ||
        futureSchema(bundle.value("preferences").toObject()) ||
        futureSchema(bundle.value("completionRecords").toObject());
}

bool quarantineSave(const QString& path)
{
    const QString suffix =
        QDateTime::currentDateTimeUtc().toString(
            QStringLiteral("yyyyMMdd-HHmmss-zzz")
        )
        + "-"
        + QString::number(
            QCoreApplication::applicationPid()
        );

    for (int attempt = 0; attempt < 100; ++attempt) {
        const QString archive =
            path + ".corrupt-" + suffix
            + "-" + QString::number(attempt);

        if (QFileInfo::exists(archive))
            continue;

        if (QFile::rename(path, archive)) {
            qWarning()
                << "CORRUPT SAVE QUARANTINED"
                << archive;

            return true;
        }

        break;
    }

    qWarning()
        << "UNABLE TO QUARANTINE SAVE"
        << path;

    return false;
}

bool rotatePreviousSave(
    const QString& path,
    const QJsonObject& previous
)
{
    if (previous.isEmpty())
        return true;

    const QString backupPath = path + ".previous";

    const auto existing =
        SaveStore::read(backupPath);

    if (existing.status == SaveStatus::UnsupportedVersion ||
        (existing.loaded() &&
         futureBundle(existing.payload))) {
        qWarning()
            << "UNSUPPORTED PREVIOUS SAVE PRESERVED"
            << backupPath;

        return false;
    }

    if (existing.status == SaveStatus::IoError)
        return false;

    if (existing.status == SaveStatus::Invalid &&
        !quarantineSave(backupPath))
        return false;

    QString error;

    if (!SaveStore::write(
            backupPath,
            previous,
            &error)) {
        qWarning()
            << "PREVIOUS SAVE ROTATION FAILED"
            << error;

        return false;
    }

    return true;
}

QStringList photographFiles()
{
    return QDir(
        QStringLiteral(":/backgrounds")
    ).entryList(QDir::Files);
}

QVariant unwrap(QVariant value)
{
    if (value.userType() == qMetaTypeId<QJSValue>())
        return value.value<QJSValue>().toVariant();

    return value;
}

QJsonObject readPreferences(QObject* root)
{
    QVariant result;

    if (!QMetaObject::invokeMethod(
            root,
            "exportPersistentPreferences",
            Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, result)))
        return QJsonObject();

    return QJsonObject::fromVariantMap(
        unwrap(result).toMap()
    );
}

bool applyPreferences(
    QObject* root,
    const QJsonObject& preferences
)
{
    QVariant result;

    const QVariant argument(
        preferences.toVariantMap()
    );

    if (!QMetaObject::invokeMethod(
            root,
            "restorePersistentPreferences",
            Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, result),
            Q_ARG(QVariant, argument)))
        return false;

    return unwrap(result).toBool();
}

bool restoreBundle(
    GameController& controller,
    const QJsonObject& bundle,
    QJsonObject& preferences
)
{
    const QJsonValue schema =
        bundle.value("schema");

    if (!schema.isDouble() ||
        schema.toDouble() != 1)
        return false;

    if (!bundle.value("session").isObject() ||
        !bundle.value("selection").isObject() ||
        !bundle.value("preferences").isObject())
        return false;

    const QJsonObject session =
        bundle.value("session").toObject();

    const QJsonObject selection =
        bundle.value("selection").toObject();

    const auto sessionState =
        SessionCodec::decode(session);

    const auto selectorState =
        SelectorCodec::decode(selection);

    const auto preferenceState =
        PreferenceCodec::decode(
            bundle.value("preferences").toObject(),
            photographFiles()
        );

    if (!sessionState ||
        !selectorState ||
        !preferenceState)
        return false;

    // Old bundles have no ledger. Validate present ledgers before modifying
    // either the restored game or selection queues.
    CompletionRecords records;
    if (bundle.contains("completionRecords")) {
        const auto value = bundle.value("completionRecords");
        if (!value.isObject())
            return false;
        auto decoded = controller.decodeCompletionRecords(value.toObject());
        if (!decoded)
            return false;
        records = std::move(*decoded);
    }

    // The current catalog puzzle must also agree
    // with the corresponding saved selection queue.
    const QStringList levels = {
        QStringLiteral("easy"),
        QStringLiteral("medium"),
        QStringLiteral("hard"),
        QStringLiteral("expert")
    };

    const int level =
        levels.indexOf(sessionState->difficulty);

    if (level >= 0) {
        const auto& queue =
            (*selectorState)[
                static_cast<std::size_t>(level)
            ];

        if (!queue.last ||
            *queue.last !=
                sessionState->puzzleId.toStdString())
            return false;
    }

    // Preserve the initial queues in case the
    // subsequent native game validation fails.
    const QJsonObject previousSelection =
        controller.exportSelection();

    if (!controller.restoreSelection(selection))
        return false;

    if (!controller.restoreSession(session)) {
        controller.restoreSelection(previousSelection);
        return false;
    }

    controller.installCompletionRecords(std::move(records));

    preferences =
        PreferenceCodec::encode(*preferenceState);

    return true;
}

} // namespace

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);

    app.setApplicationName("Sudoku8020");
    app.setApplicationVersion("0.8.0");
    app.setOrganizationName("org.sudoku8020");

    const QStringList args = app.arguments();

    const bool practiceMode =
        args.contains("--practice");

    const bool completionTest =
        args.contains("--completion-test");

    const bool noSave =
        args.contains("--no-save");

    const int pathOption =
        args.indexOf("--save-path");

    const bool explicitPath = pathOption >= 0;

    QString savePath;

    if (explicitPath) {
        if (args.count("--save-path") != 1 ||
            pathOption + 1 >= args.size() ||
            noSave) {
            qCritical() << "Invalid save-path arguments";
            return EXIT_FAILURE;
        }

        savePath = args.at(pathOption + 1);

        if (!QFileInfo(savePath).isAbsolute()) {
            qCritical() << "Save path must be absolute";
            return EXIT_FAILURE;
        }

    } else {
        const QString dataDirectory =
            QStandardPaths::writableLocation(
                QStandardPaths::AppDataLocation
            );

        if (!dataDirectory.isEmpty()) {
            savePath = dataDirectory
                + "/session-v1.json";
        }
    }

    bool savingEnabled =
        !noSave &&
        (explicitPath ||
         (!practiceMode && !completionTest));

    QString saveWarning;
    QString recoveryNotice;

    // Prevent simultaneous instances from writing
    // different sessions to the same save file.
    std::unique_ptr<QLockFile> saveLock;

    if (savingEnabled) {
        if (savePath.isEmpty() ||
            !QDir().mkpath(
                QFileInfo(savePath).absolutePath()
            )) {
            savingEnabled = false;

            saveWarning =
                QStringLiteral("Save directory unavailable");

        } else {
            saveLock = std::make_unique<QLockFile>(
                savePath + ".lock"
            );

            saveLock->setStaleLockTime(0);

            if (!saveLock->tryLock(0)) {
                qCritical()
                    << "Save is locked by another instance:"
                    << savePath;

                return EXIT_FAILURE;
            }
        }
    }

    GameController controller;

    controller.setSessionPaused(true);

    if (!controller.initializeCatalog()) {
        qCritical() << "Unable to initialize puzzle catalog";
        return EXIT_FAILURE;
    }

    bool restored = false;
    bool loaded = false;

    QJsonObject restoredPreferences;
    QJsonObject lastSaved;

    auto restorePrevious = [&]() {
        const QString backupPath =
            savePath + ".previous";

        const auto backup =
            SaveStore::read(backupPath);

        if (!backup.loaded() ||
            futureBundle(backup.payload))
            return false;

        if (!restoreBundle(
                controller,
                backup.payload,
                restoredPreferences))
            return false;

        restored = true;
        loaded = true;

        recoveryNotice =
            QStringLiteral("Previous saved game recovered");

        qInfo() << "PREVIOUS SAVE RECOVERED"
                << backupPath;

        // Leave lastSaved empty so the primary save
        // will be recreated from the recovered state.
        return true;
    };

    auto recoverCorruptSave = [&]() {
        if (!quarantineSave(savePath)) {
            savingEnabled = false;

            saveWarning =
                QStringLiteral(
                    "Save damaged; progress not saved"
                );

            return;
        }

        if (!restorePrevious()) {
            recoveryNotice =
                QStringLiteral(
                    "Damaged save archived; new puzzle"
                );

            qInfo()
                << "FRESH SESSION AFTER CORRUPTION";
        }
    };

    if (savingEnabled) {
        qInfo() << "SAVE PATH" << savePath;

        const SaveReadResult saved =
            SaveStore::read(savePath);

        if (saved.loaded()) {
            if (futureBundle(saved.payload)) {
                savingEnabled = false;

                saveWarning =
                    QStringLiteral(
                        "Save version unsupported"
                    );

                qWarning()
                    << "SAVE PRESERVED:"
                    << savePath
                    << "future session schema";

            } else {
                restored = restoreBundle(
                    controller,
                    saved.payload,
                    restoredPreferences
                );

                if (restored) {
                    loaded = true;
                    lastSaved = saved.payload;

                    qInfo()
                        << "STARTUP RESTORATION COMPLETE";

                } else {
                    recoverCorruptSave();
                }
            }

        } else if (saved.status == SaveStatus::Invalid) {
            recoverCorruptSave();

        } else if (saved.status == SaveStatus::Missing) {
            if (!restorePrevious())
                qInfo() << "NO PREVIOUS SAVE";

        } else {
            savingEnabled = false;

            saveWarning =
                saved.status == SaveStatus::UnsupportedVersion
                ? QStringLiteral(
                    "Save version unsupported"
                  )
                : QStringLiteral(
                    "Save unreadable; progress not saved"
                  );

            qWarning() << "SAVE PRESERVED:"
                       << savePath
                       << saved.error;
        }

    } else {
        qInfo() << "PERSISTENCE DISABLED";
    }

    if (!loaded) {
        loaded = completionTest
            ? controller.loadPuzzle(QStringLiteral(
                "034678912"
                "672195348"
                "198342567"
                "859761423"
                "426853791"
                "713924856"
                "961537284"
                "287419635"
                "345286179"
              ))
            : practiceMode
              ? controller.loadDemo()
              : controller.newGame(
                    QStringLiteral("easy")
                );

        if (completionTest) {
            qInfo() << "COMPLETION TEST MODE:"
                    << "Enter 5 in the first cell.";
        }
    }

    if (!loaded) {
        qCritical() << "Unable to load initial puzzle";
        return EXIT_FAILURE;
    }

    qInfo() << "INITIAL PUZZLE"
            << controller.puzzleId()
            << controller.difficulty();

    QQuickView view;

    view.setTitle("Sudoku8020");

    view.setResizeMode(
        QQuickView::SizeRootObjectToView
    );

    view.rootContext()->setContextProperty(
        "gameController",
        &controller
    );

    view.setSource(
        QUrl("qrc:/qml/Main.qml")
    );

    if (view.status() == QQuickView::Error ||
        !view.rootObject())
        return EXIT_FAILURE;

    QObject* root = view.rootObject();

    if (restored) {
        if (!applyPreferences(
                root,
                restoredPreferences)) {

            savingEnabled = false;

            saveWarning =
                QStringLiteral(
                    "Settings restore failed; save preserved"
                );

            qWarning()
                << "QML PREFERENCE RESTORATION FAILED";

        } else {
            qInfo()
                << "QML PREFERENCE RESTORATION COMPLETE";
        }

        if (controller.completed()) {
            QMetaObject::invokeMethod(
                root,
                "showVictory",
                Qt::DirectConnection
            );
        }
    }

    root->setProperty(
        "persistenceWarning",
        saveWarning
    );

    auto saveNow = [&]() {
        if (!savingEnabled)
            return;

        const QJsonObject preferences =
            readPreferences(root);

        const QJsonObject session =
            controller.exportSession();

        const QJsonObject selection =
            controller.exportSelection();

        if (session.isEmpty() ||
            selection.isEmpty() ||
            !PreferenceCodec::decode(
                preferences,
                photographFiles()
            )) {
            root->setProperty(
                "persistenceWarning",
                QStringLiteral("Unable to capture save state")
            );

            qWarning() << "SAVE SNAPSHOT REJECTED";
            return;
        }

        QJsonObject bundle;

        bundle.insert("schema", 1);
        bundle.insert("session", session);
        bundle.insert("selection", selection);
        bundle.insert("preferences", preferences);
        bundle.insert("completionRecords", controller.exportCompletionRecords());

        if (bundle == lastSaved)
            return;

        // Retain the previous successfully committed
        // snapshot before replacing the primary save.
        if (!rotatePreviousSave(savePath, lastSaved)) {
            qWarning()
                << "PREVIOUS SAVE NOT UPDATED";
        }

        QString error;

        if (!SaveStore::write(
                savePath,
                bundle,
                &error)) {
            root->setProperty(
                "persistenceWarning",
                QStringLiteral("Unable to save progress")
            );

            qWarning() << "SAVE FAILED" << error;
            return;
        }

        lastSaved = bundle;

        root->setProperty(
            "persistenceWarning",
            QString()
        );

        qInfo() << "SESSION SAVED"
                << controller.puzzleId()
                << "elapsed:" << controller.elapsedSeconds()
                << "hints:" << controller.hintsUsed();
    };

    QTimer debounce;

    debounce.setSingleShot(true);
    debounce.setInterval(250);

    QObject::connect(
        &debounce,
        &QTimer::timeout,
        &view,
        saveNow
    );

    auto requestSave = [&]() {
        if (savingEnabled)
            debounce.start();
    };

    const auto saveOnBoardChanged = QObject::connect(
        &controller,
        &GameController::boardChanged,
        &view,
        requestSave
    );

    const auto saveOnSelectionChanged = QObject::connect(
        &controller,
        &GameController::selectionChanged,
        &view,
        requestSave
    );

    const auto saveOnModeChanged = QObject::connect(
        &controller,
        &GameController::modeChanged,
        &view,
        requestSave
    );

    const auto saveOnPreferencesChanged = QObject::connect(
        &controller,
        &GameController::preferencesChanged,
        &view,
        requestSave
    );

    const auto saveOnCatalogChanged = QObject::connect(
        &controller,
        &GameController::catalogChanged,
        &view,
        requestSave
    );

    const auto saveOnIdentityChanged = QObject::connect(
        &controller,
        &GameController::puzzleIdentityChanged,
        &view,
        requestSave
    );

    QTimer periodicSave;

    periodicSave.setInterval(5000);

    QObject::connect(
        &periodicSave,
        &QTimer::timeout,
        &view,
        saveNow
    );

    QMetaObject::Connection preferenceSaveConnection;

    if (savingEnabled) {
        preferenceSaveConnection = QObject::connect(
            root,
            SIGNAL(persistentPreferencesChanged()),
            &debounce,
            SLOT(start())
        );

        if (!preferenceSaveConnection) {
            qWarning()
                << "Preference save notification unavailable";
        }

        periodicSave.start();

        // Establish the first complete save.
        saveNow();

        if (!recoveryNotice.isEmpty() &&
            !lastSaved.isEmpty()) {
            root->setProperty(
                "persistenceWarning",
                recoveryNotice
            );
        }
    }

    bool shutdownInProgress = false;

    const auto saveOnApplicationState = QObject::connect(
        &app,
        &QGuiApplication::applicationStateChanged,
        &view,
        [&](Qt::ApplicationState state) {
            if (!shutdownInProgress &&
                state != Qt::ApplicationActive) {
                controller.setSessionPaused(true);

                debounce.stop();
                saveNow();
            }
        }
    );

    const auto saveOnQuit = QObject::connect(
        &app,
        &QCoreApplication::aboutToQuit,
        &view,
        [&]() {
            shutdownInProgress = true;

            controller.setSessionPaused(true);

            debounce.stop();
            periodicSave.stop();

            saveNow();

            qInfo() << "SESSION SHUTDOWN COMPLETE";
        }
    );

    // Signal handlers only set a flag; all Qt work
    // and file operations remain on the event thread.
    std::signal(SIGINT, shutdownHandler);
    std::signal(SIGTERM, shutdownHandler);

#ifdef SIGHUP
    std::signal(SIGHUP, shutdownHandler);
#endif

    QTimer shutdownPoll;

    shutdownPoll.setInterval(100);

    QObject::connect(
        &shutdownPoll,
        &QTimer::timeout,
        &app,
        [&]() {
            if (shutdownRequested)
                app.quit();
        }
    );

    shutdownPoll.start();

    view.resize(480, 640);

    if (args.contains("--windowed")) {
        view.show();
    } else {
        view.showFullScreen();
    }

    const int exitStatus = app.exec();

    // Persistence callbacks reference local objects.
    // Disconnect them while every dependency is alive.

    QObject::disconnect(saveOnApplicationState);
    QObject::disconnect(saveOnQuit);

    QObject::disconnect(saveOnBoardChanged);
    QObject::disconnect(saveOnSelectionChanged);
    QObject::disconnect(saveOnModeChanged);
    QObject::disconnect(saveOnPreferencesChanged);
    QObject::disconnect(saveOnCatalogChanged);
    QObject::disconnect(saveOnIdentityChanged);

    QObject::disconnect(preferenceSaveConnection);

    shutdownPoll.stop();
    debounce.stop();
    periodicSave.stop();

    // The final save has already completed. No further
    // persistence operations are required.

    if (saveLock && saveLock->isLocked()) {
        saveLock->unlock();

        qInfo() << "SESSION SAVE LOCK RELEASED";
    }

    // Unload the interface while its controller and
    // other C++ dependencies are still available.

    view.hide();
    view.setSource(QUrl());
    view.releaseResources();

    qInfo() << "SESSION TEARDOWN COMPLETE";

    return exitStatus;
}
