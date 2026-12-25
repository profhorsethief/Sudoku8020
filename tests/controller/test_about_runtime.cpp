// SPDX-License-Identifier: GPL-3.0-or-later
// Device-only application-interface regression; never opens a save store.
#include "gamecontroller.hpp"

#include <QColor>
#include <QCoreApplication>
#include <QEventLoop>
#include <QGuiApplication>
#include <QMetaObject>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QUrl>
#include <QVariant>

#include <cstdlib>
#include <iostream>

namespace {
int passed = 0;
int failed = 0;

void check(bool condition, const char* name)
{
    condition ? ++passed : ++failed;
    std::cout << (condition ? "PASS: " : "FAIL: ") << name << std::endl;
}

int summary()
{
    std::cout << "Passed: " << passed << "\nFailed: " << failed << std::endl;
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

bool call(QObject* root, const char* method)
{
    return QMetaObject::invokeMethod(root, method, Qt::DirectConnection);
}

bool call(QObject* root, const char* method, int value)
{
    return QMetaObject::invokeMethod(root, method, Qt::DirectConnection,
                                     Q_ARG(QVariant, QVariant(value)));
}

bool flag(QObject* root, const char* name)
{
    return root->property(name).toBool();
}
} // namespace

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    GameController controller;
    controller.setSessionPaused(true);

    const bool initialized = controller.initializeCatalog() &&
                             controller.newGame(QStringLiteral("easy"));
    check(initialized, "Independent catalog game initialized");
    if (!initialized)
        return summary();

    const auto puzzle = controller.puzzleId();
    const auto cells = controller.cells();
    const auto records = controller.completionRecords();

    {
        QQuickView view;
        view.rootContext()->setContextProperty("gameController", &controller);
        view.setSource(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
        auto* root = view.rootObject();
        const bool loaded = view.status() == QQuickView::Ready && root;
        check(loaded, "Real application QML loaded");
        if (!loaded)
            return summary();

        const QVariant photo = root->property("backgroundIndex");
        const QVariant choice = root->property("backgroundChoice");
        const QVariant opacity = root->property("opacityPercent");
        const QVariant enabled = root->property("photographicBackground");

        check(call(root, "openMenu") && flag(root, "menuOpen") &&
              root->property("menuCount").toInt() == 10,
              "Ten-item main menu opens with About appended");

        check(call(root, "activateMenuItem", 9) &&
              flag(root, "aboutOpen") && flag(root, "menuOpen") &&
              flag(root, "sessionShouldPause") &&
              !flag(root, "statisticsOpen") && !flag(root, "galleryOpen"),
              "About opens without resuming or switching the puzzle");

        QCoreApplication::processEvents(QEventLoop::AllEvents);
        auto* overlay = root->findChild<QObject*>("aboutOverlay");
        auto* version = root->findChild<QObject*>("aboutVersionText");
        auto* button = root->findChild<QObject*>("aboutBackButton");
        check(overlay && button &&
              overlay->property("color").value<QColor>().alpha() == 255 &&
              root->property("releaseVersion").toString() == "0.8.0" &&
              version && version->property("text").toString() == "Version 0.8.0",
              "Opaque About screen displays release version and Back");

        check(call(root, "closeAbout") && !flag(root, "aboutOpen") &&
              flag(root, "menuOpen") && root->property("menuIndex").toInt() == 9,
              "Back returns to the About menu item");

        check(call(root, "activateMenuItem", 8) &&
              flag(root, "statisticsOpen") &&
              call(root, "closeStatistics") &&
              root->property("menuIndex").toInt() == 8,
              "Puzzle records remains accessible at its original index");

        check(call(root, "activateMenuItem", 6) &&
              flag(root, "appearanceOpen") &&
              root->property("menuCount").toInt() == 8 &&
              call(root, "activateMenuItem", 7) &&
              flag(root, "galleryOpen") &&
              call(root, "closeGallery") &&
              call(root, "returnToGameMenu") &&
              root->property("menuCount").toInt() == 10,
              "Appearance and gallery retain their existing menu actions");

        check(call(root, "activateMenuItem", 9) &&
              call(root, "closeMenu") &&
              !flag(root, "aboutOpen") && !flag(root, "menuOpen") &&
              controller.puzzleId() == puzzle &&
              controller.cells() == cells &&
              controller.completionRecords() == records &&
              root->property("backgroundIndex") == photo &&
              root->property("backgroundChoice") == choice &&
              root->property("opacityPercent") == opacity &&
              root->property("photographicBackground") == enabled,
              "About and menu navigation preserve puzzle, records and appearance");
    }
    return summary();
}
