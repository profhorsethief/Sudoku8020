// SPDX-License-Identifier: GPL-3.0-or-later
// Native Qt Quick regression. No save store or real gameplay data.
#include "gamecontroller.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QGuiApplication>
#include <QMetaObject>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QSet>
#include <QStringList>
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

int value(QObject* root, const char* name)
{
    return root->property(name).toInt();
}

void collect(QQuickItem* item, QStringList& photos, bool& ready)
{
    if (item->objectName() == QStringLiteral("galleryThumbnail")) {
        photos.append(item->property("source").toUrl().fileName());
        ready = ready && item->property("status").toInt() == 1;
    }
    for (auto* child : item->childItems())
        collect(child, photos, ready);
}
} // namespace

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    GameController controller;
    controller.setSessionPaused(true);
    const bool initialized = controller.initializeCatalog() &&
                             controller.newGame(QStringLiteral("easy"));
    check(initialized, "Independent catalog puzzle initialized");
    if (!initialized)
        return summary();
    const auto puzzle = controller.puzzleId();
    const auto cells = controller.cells();

    {
        QQuickView view;
        view.rootContext()->setContextProperty("gameController", &controller);
        view.setSource(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
        auto* root = view.rootObject();
        const bool loaded = view.status() == QQuickView::Ready && root;
        check(loaded, "Load real QML application");
        if (!loaded)
            return summary();

        const bool defaults = root->setProperty("backgroundChoice", -1) &&
            root->setProperty("backgroundIndex", 0) &&
            root->setProperty("photographicBackground", false);
        check(defaults && call(root, "openMenu") &&
              call(root, "activateMenuItem", 6) &&
              value(root, "menuCount") == 8 &&
              call(root, "activateMenuItem", 7) &&
              root->property("galleryOpen").toBool() &&
              value(root, "galleryIndex") == 0,
              "Gallery opens from Appearance at current photograph");

        check(value(root, "galleryPageCount") == 7 &&
              value(root, "galleryVisibleCount") == 6,
              "41 photographs span seven six-slot pages");

        const auto resources = QDir(":/backgrounds").entryList(
            QStringList{QStringLiteral("*.jpg")}, QDir::Files);
        QSet<QString> seen;
        bool pages = true;
        bool images = true;
        for (int i = 0; i < 7; ++i) {
            QCoreApplication::processEvents(QEventLoop::AllEvents);
            QStringList photos;
            collect(root, photos, images);
            const int count = i == 6 ? 5 : 6;
            pages = pages && value(root, "galleryPage") == i &&
                    value(root, "galleryIndex") == i * 6 &&
                    value(root, "galleryVisibleCount") == count &&
                    photos.size() == count;
            for (const auto& name : photos) {
                if (!resources.contains(name) || seen.contains(name))
                    images = false;
                seen.insert(name);
            }
            if (!call(root, "nextGalleryPage"))
                pages = false;
        }
        check(pages && value(root, "galleryPage") == 0 &&
              value(root, "galleryIndex") == 0,
              "Every page has correct item count and wraps to first");
        check(images && seen.size() == 41,
              "All 41 actual thumbnail Images load exactly once across pages");
        check(call(root, "moveGallery", -1) &&
              value(root, "galleryIndex") == 40 &&
              call(root, "moveGallery", 1) &&
              value(root, "galleryIndex") == 0 &&
              call(root, "moveGallery", 3) &&
              value(root, "galleryIndex") == 3 &&
              call(root, "moveGallery", -3) &&
              value(root, "galleryIndex") == 0,
              "Directional navigation wraps without exceeding inventory");

        check(value(root, "backgroundChoice") == -1 &&
              value(root, "backgroundIndex") == 0 &&
              !root->property("photographicBackground").toBool(),
              "Browsing does not alter saved appearance preferences");

        check(call(root, "moveGallery", -1) &&
              call(root, "closeGallery") &&
              !root->property("galleryOpen").toBool() &&
              root->property("appearanceOpen").toBool() &&
              value(root, "menuIndex") == 7 &&
              value(root, "backgroundChoice") == -1 &&
              value(root, "backgroundIndex") == 0 &&
              !root->property("photographicBackground").toBool(),
              "Cancel preserves random mode, current photograph and visibility");

        check(call(root, "activateMenuItem", 7) &&
              value(root, "galleryIndex") == 0 &&
              call(root, "moveGallery", -1) &&
              call(root, "applyGallery") &&
              value(root, "backgroundChoice") == 40 &&
              value(root, "backgroundIndex") == 40 &&
              root->property("photographicBackground").toBool() &&
              root->property("backgroundSource").toString() ==
                  QStringLiteral("qrc:/backgrounds/personal-lone-coastal-tree.jpg") &&
              !root->property("galleryOpen").toBool() &&
              value(root, "menuIndex") == 7,
              "Select enables photograph and sets stable manual choice");

        check(call(root, "selectNewPuzzleBackground") &&
              value(root, "backgroundIndex") == 40 &&
              call(root, "activateMenuItem", 7) &&
              value(root, "galleryIndex") == 40,
              "Fixed choice persists for new puzzles and reopens on selected page");

        check(call(root, "closeGallery") &&
              call(root, "returnToGameMenu") &&
              call(root, "closeMenu") &&
              !root->property("menuOpen").toBool() &&
              controller.puzzleId() == puzzle && controller.cells() == cells,
              "Returning to gameplay preserves puzzle and every cell");
    }
    return summary();
}
