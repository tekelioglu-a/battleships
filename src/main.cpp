#include "gui/mainwindow.h"
#include "gui/localization.h"

#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QMenu>
#include <QMenuBar>
#include <QStringList>
#include <QTimer>

namespace {

// Exercise the real application window without a human or display server.
// Help dialog content is checked manually in Stage 2.
void scheduleSmokeTest(QApplication &app, MainWindow &window)
{
    QTimer::singleShot(0, &window, [&app, &window]() {
        auto *gameMenu = window.findChild<QMenu *>(QStringLiteral("gameMenu"));
        auto *helpMenu = window.findChild<QMenu *>(QStringLiteral("helpMenu"));
        auto *newGameAction =
            window.findChild<QAction *>(QStringLiteral("newGameAction"));
        auto *exitAction = window.findChild<QAction *>(QStringLiteral("exitAction"));
        auto *rulesAction =
            window.findChild<QAction *>(QStringLiteral("rulesAction"));
        auto *aboutAction =
            window.findChild<QAction *>(QStringLiteral("aboutAction"));

        if (!window.isVisible() || window.windowTitle().isEmpty()
            || !window.centralWidget()
            || !gameMenu || !helpMenu
            || !window.menuBar()->actions().contains(gameMenu->menuAction())
            || !window.menuBar()->actions().contains(helpMenu->menuAction())
            || !newGameAction || !newGameAction->isEnabled()
            || !exitAction || !exitAction->isEnabled()
            || !rulesAction || !rulesAction->isEnabled()
            || !aboutAction || !aboutAction->isEnabled()
            || !gameMenu->actions().contains(newGameAction)
            || !gameMenu->actions().contains(exitAction)
            || !helpMenu->actions().contains(rulesAction)
            || !helpMenu->actions().contains(aboutAction)) {
            qCritical() << "Stage 2 smoke test failed: window or menu state";
            app.exit(1);
            return;
        }

        // Test the actual Exit action, not merely the existence of a menu item.
        exitAction->trigger();
        if (window.isVisible()) {
            qCritical() << "Stage 2 smoke test failed: Exit did not close window";
            app.exit(1);
            return;
        }

        qInfo() << "Stage 2 smoke test passed";
        app.exit(0);
    });
}

} // namespace

int main(int argc, char *argv[])
{
    // Exactly one QApplication owns the event loop for this Widgets application.
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("battleships"));
    QCoreApplication::setApplicationVersion(QStringLiteral(BATTLESHIPS_VERSION));

    // The smoke test is independent of any real user preference.
    using namespace battleships::i18n;
    if (!app.arguments().contains(QStringLiteral("--smoke-test"))) {
        setLanguage(loadPreferredLanguage());
    }

    MainWindow window;
    window.show();

    if (app.arguments().contains(QStringLiteral("--smoke-test"))) {
        // Explicitly control the exit code during the automated test.
        app.setQuitOnLastWindowClosed(false);
        scheduleSmokeTest(app, window);
    }

    // Process events until the last window closes or the application exits.
    return app.exec();
}
