// SPDX-License-Identifier: GPL-3.0-or-later
// Device-only test: no persistent storage, no production save path.
#include "gamecontroller.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QGuiApplication>
#include <QImage>
#include <QImageReader>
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

void check(bool condition, const char* label)
{
    if (condition)
        ++passed;
    else
        ++failed;

    std::cout << (condition ? "PASS: " : "FAIL: ")
              << label << std::endl;
}

int summary()
{
    std::cout << "\n=== BACKGROUND RUNTIME TEST SUMMARY ===\n"
              << "Passed: " << passed << "\n"
              << "Failed: " << failed << std::endl;

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

QString filename(QObject* root)
{
    const QString source = root->property("backgroundSource").toString();
    const QString prefix = QStringLiteral("qrc:/backgrounds/");

    return source.startsWith(prefix) ? source.mid(prefix.size())
                                     : QString();
}

bool advance(QObject* root, int delta)
{
    return QMetaObject::invokeMethod(
        root, "adjustBackgroundChoice", Qt::DirectConnection,
        Q_ARG(QVariant, QVariant(delta))
    );
}

bool ready(QObject* root)
{
    // Main.qml performs synchronous loading. The extra event processing also
    // lets bindings settle before checking the actual QML Image status.
    QCoreApplication::processEvents(QEventLoop::AllEvents);

    const QUrl source(root->property("backgroundSource").toString());

    for (QObject* item : root->findChildren<QObject*>()) {
        const QVariant candidate = item->property("source");
        const QVariant status = item->property("status");

        // QtQuick Image.Ready == 1.
        if (candidate.isValid() && status.isValid() &&
            candidate.toUrl() == source && status.toInt() == 1)
            return true;
    }

    return false;
}

} // namespace

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);

    const QStringList resources =
        QDir(QStringLiteral(":/backgrounds")).entryList(
            QStringList{QStringLiteral("*.jpg")}, QDir::Files
        );

    check(resources.size() == 41, "Discover 41 JPEG resources");

    bool decoded = true;

    for (const QString& name : resources) {
        QImageReader reader(QStringLiteral(":/backgrounds/") + name);
        const QImage image = reader.read();

        if (image.isNull() || image.size() != QSize(480, 640)) {
            decoded = false;
            std::cout << "Decode failed: " << name.toStdString()
                      << " (" << reader.errorString().toStdString()
                      << ")" << std::endl;
        } else {
            std::cout << "DECODE OK: " << name.toStdString()
                      << " 480x640" << std::endl;
        }
    }

    check(decoded && resources.size() == 41,
          "Native Qt JPEG decoding and dimensions for every photo");

    GameController controller;
    controller.setSessionPaused(true);

    const bool initialized = controller.initializeCatalog() &&
        controller.newGame(QStringLiteral("easy"));

    check(initialized, "Initialize independent test puzzle");

    if (!initialized)
        return summary();

    const auto originalCells = controller.cells();
    const auto originalPuzzle = controller.puzzleId();

    // Deliberately do not show a window or create any save store.
    {
        QQuickView view;
        view.rootContext()->setContextProperty(
            QStringLiteral("gameController"), &controller
        );
        view.setSource(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

        QObject* root = view.rootObject();

        const bool loaded = view.status() == QQuickView::Ready && root;
        check(loaded, "Load actual application QML");

        if (!loaded)
            return summary();

        const int count = resources.size();
        bool manual = root->setProperty("backgroundChoice", -1);
        bool allReady = true;
        QSet<QString> visited;

        for (int i = 0; i < count; ++i) {
            if (!advance(root, 1) ||
                root->property("backgroundChoice").toInt() != i ||
                root->property("backgroundIndex").toInt() != i)
                manual = false;

            const QString name = filename(root);
            if (!resources.contains(name))
                manual = false;

            visited.insert(name);

            if (!ready(root)) {
                allReady = false;
                std::cout << "QML IMAGE NOT READY: "
                          << name.toStdString() << std::endl;
            }
        }

        check(manual && count == 41 && visited.size() == 41,
              "Manual QML selection traverses every embedded photo");
        check(allReady && count == 41,
              "Actual QML Image reaches Ready for all 41 photos");

        const bool wrap =
            advance(root, 1) &&
            root->property("backgroundChoice").toInt() == -1 &&
            advance(root, -1) &&
            root->property("backgroundChoice").toInt() == count - 1 &&
            filename(root) == QStringLiteral("personal-lone-coastal-tree.jpg") &&
            advance(root, 1) &&
            root->property("backgroundChoice").toInt() == -1 &&
            advance(root, 1) &&
            root->property("backgroundChoice").toInt() == 0 &&
            filename(root) == QStringLiteral("mountains-01.jpg");

        check(wrap, "Manual selection wraps through Random at both ends");

        bool random = advance(root, -1) &&
            root->property("backgroundChoice").toInt() == -1;

        constexpr int trials = 128;

        for (int i = 0; i < trials; ++i) {
            const QString previous = filename(root);

            if (!QMetaObject::invokeMethod(
                    root, "changeBackgroundNow", Qt::DirectConnection
                ) ||
                root->property("backgroundChoice").toInt() != -1 ||
                filename(root) == previous ||
                !resources.contains(filename(root)) ||
                !ready(root)) {
                std::cout << "Random selection failed at trial "
                          << (i + 1) << std::endl;
                random = false;
            }
        }

        check(random, "128 actual QML random changes with no immediate repeats");

        const bool initiallyEnabled =
            root->property("photographicBackground").toBool();

        const QString previous = filename(root);

        bool toggle = QMetaObject::invokeMethod(
            root, "togglePhotograph", Qt::DirectConnection
        );

        toggle = toggle &&
            root->property("photographicBackground").toBool() != initiallyEnabled &&
            filename(root) == previous;

        toggle = QMetaObject::invokeMethod(
            root, "togglePhotograph", Qt::DirectConnection
        ) && toggle;

        check(toggle &&
              root->property("photographicBackground").toBool() == initiallyEnabled &&
              filename(root) == previous,
              "Photograph toggle preserves selected photo");

        check(controller.puzzleId() == originalPuzzle &&
              controller.cells() == originalCells,
              "All appearance changes preserve puzzle and every cell");
    }

    return summary();
}
