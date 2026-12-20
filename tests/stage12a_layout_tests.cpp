#include "mainwindow.h"
#include "gui_test_support.h"
#include "test_support.h"
#include "localization.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QTableWidget>
#include <QDebug>
#include <QFont>
#include <QStyleFactory>
#include <cstdlib>
#include <iostream>

namespace {
using namespace battleships;
using namespace battleships::tests;

QString snapshotPrefix;
bool requireVga = false;

/**
 * @brief Check that both complete grids and the actionable controls are on-screen.
 * @param window Visible production application window.
 * @param deployment True if the placement panel rather than battle log is visible.
 * @param minimumGrid Minimum expected width in logical pixels.
 */
void verifyLayout(MainWindow &window, bool deployment, int minimumGrid)
{
    QApplication::processEvents();
    const auto *own = window.findChild<BoardWidget *>("humanBoard");
    const auto *enemy = window.findChild<BoardWidget *>("enemyBoard");
    REQUIRE(own && enemy);
    const QRect a(own->mapTo(&window,own->gridRect().topLeft()),own->gridRect().size());
    const QRect b(enemy->mapTo(&window,enemy->gridRect().topLeft()),enemy->gridRect().size());
    CHECK(a.width() == a.height() && a.size() == b.size());
    CHECK(a.width() >= minimumGrid);
    CHECK(a.right() < b.left());
    CHECK(window.rect().contains(a) && window.rect().contains(b));
    const auto checkWidget = [&](const char *name) {
        const auto *w = window.findChild<QWidget *>(QString::fromLatin1(name));
        CHECK(w && w->isVisible());
        if (w) {
            const QRect bounds(w->mapTo(&window,QPoint()),w->size());
            CHECK(window.rect().contains(bounds));
            if (auto *label = qobject_cast<const QLabel *>(w)) {
                if (label->wordWrap()) CHECK(label->heightForWidth(label->width()) <= label->height());
                else CHECK(label->fontMetrics().horizontalAdvance(label->text()) <= label->contentsRect().width());
            }
            if (auto *button = qobject_cast<const QPushButton *>(w))
                CHECK(button->sizeHint().width() <= button->width());
        }
    };
    for (auto name : {"phaseLabel","boardLegend","humanBoardHeading","enemyBoardHeading",
                      "humanFleetStrip","enemyFleetStrip"}) checkWidget(name);
    if (deployment) {
        for (auto name : {"shipSelector","orientationLabel","rotateButton","removeButton",
                          "autoPlaceButton","clearFleetButton","startBattleButton"}) checkWidget(name);
    } else {
        checkWidget("battleLog");
        checkWidget("fleetCounts");
    }
    // A console diagnostic is visible on Windows CI even when Qt routes
    // qInfo() messages to the platform debugger rather than stderr.
    std::cout << (deployment ? "deployment" : "battle")
              << " client " << window.width() << 'x' << window.height()
              << " grid " << a.width() << 'x' << a.height() << '\n';
}

/** @brief Run the real compact layout, then exercise deployment, firing and About. */
void testCompact()
{
    for (auto language : {i18n::Language::English, i18n::Language::Turkish}) {
        i18n::setLanguage(language);
        MainWindow window(62, 123, 0);
        window.show();
        QApplication::processEvents();
        if (requireVga) {
            CHECK(QGuiApplication::primaryScreen()->size() == QSize(640,480));
            qInfo() << "Initial frame:" << window.frameGeometry() << "available:" << QGuiApplication::primaryScreen()->availableGeometry();
            CHECK(QGuiApplication::primaryScreen()->availableGeometry().contains(window.frameGeometry()));
            verifyLayout(window,true,230);
        }
        // A 624 x 400 client leaves 16 x 80 pixels on a physical VGA screen
        // for the frame/title bar and (where present) the OS taskbar.
        window.resize(624,400);
        QApplication::processEvents();
        std::cout << "window minimum " << window.minimumWidth() << 'x' << window.minimumHeight()
                  << " hint " << window.minimumSizeHint().width() << 'x' << window.minimumSizeHint().height()
                  << " central hint " << window.centralWidget()->minimumSizeHint().width()
                  << 'x' << window.centralWidget()->minimumSizeHint().height() << '\n';
        CHECK(window.size() == QSize(624,400));
        verifyLayout(window,true,200);
        auto *autoPlace = window.findChild<QPushButton *>("autoPlaceButton");
        auto *start = window.findChild<QPushButton *>("startBattleButton");
        auto *own = window.findChild<BoardWidget *>("humanBoard");
        auto *enemy = window.findChild<BoardWidget *>("enemyBoard");
        auto *about = window.findChild<QAction *>("aboutAction");
        REQUIRE(autoPlace && start && own && enemy && about);
        auto *hard = window.findChild<QAction *>("hardDifficultyAction");
        REQUIRE(hard);
        hard->trigger();
        autoPlace->click();
        own->clearEffects();
        CHECK(own->visibleShipCount() == 5 && start->isEnabled());
        verifyLayout(window,true,200);
        if (!snapshotPrefix.isEmpty() && language == i18n::Language::Turkish) {
            // Capture the entire VGA-size client without a taskbar reservation.
            window.resize(624,440);
            verifyLayout(window,true,230);
            CHECK(window.grab().save(snapshotPrefix + "-deployment.png"));
            window.resize(624,400);
            QApplication::processEvents();
        }
        start->click();
        QApplication::processEvents();
        verifyLayout(window,false,200);
        clickCell(*enemy,{0,0});
        QApplication::processEvents();
        CHECK(enemy->displayedCell({0,0}) != BoardWidget::DisplayCell::Unknown);
        CHECK(window.findChild<QPlainTextEdit *>("battleLog")->toPlainText().contains("A1"));
        own->clearEffects();
        enemy->clearEffects();
        if (!snapshotPrefix.isEmpty() && language == i18n::Language::Turkish) {
            window.resize(624,440);
            verifyLayout(window,false,230);
            CHECK(window.grab().save(snapshotPrefix + "-battle.png"));
            window.resize(624,400);
            QApplication::processEvents();
        }
        // The secondary information windows remain accessible on the same
        // monitor. Their contents may scroll, but their close controls fit.
        auto *heatmap = window.findChild<QAction *>("heatmapAction");
        REQUIRE(heatmap && heatmap->isEnabled());
        heatmap->trigger();
        QApplication::processEvents();
        auto *heatmapDialog = window.findChild<QDialog *>("heatmapDialog");
        REQUIRE(heatmapDialog && heatmapDialog->isVisible());
        if (requireVga) {
            qInfo() << "Heatmap frame" << heatmapDialog->frameGeometry();
            CHECK(QGuiApplication::primaryScreen()->availableGeometry().contains(heatmapDialog->frameGeometry()));
        }
        CHECK(heatmapDialog->findChild<QTableWidget *>("heatmapGrid")->rowCount() == 10);
        heatmapDialog->close();
        for (auto name : {"historyAction", "audioVisualAction", "rulesAction"}) {
            auto *action = window.findChild<QAction *>(QString::fromLatin1(name));
            REQUIRE(action && action->isEnabled());
            bool dialogSeen = false;
            QTimer::singleShot(0,&window,[&] {
                if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
                    dialogSeen = true;
                    if (requireVga) {
                        qInfo() << dialog->windowTitle() << "frame" << dialog->frameGeometry();
                        CHECK(QGuiApplication::primaryScreen()->availableGeometry().contains(dialog->frameGeometry()));
                    }
                    dialog->reject();
                }
            });
            action->trigger();
            CHECK(dialogSeen);
        }
        bool seen = false;
        QTimer::singleShot(0,&window,[&] {
            auto *dialog = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (!dialog) return;
            seen = true;
            CHECK(dialog->text().contains(QStringLiteral("Karen Büyükaşıkoğlu")));
            CHECK(dialog->text().contains(QStringLiteral("(C) 2026")));
            CHECK(dialog->text().contains(QStringLiteral(BATTLESHIPS_VERSION)));
            CHECK(dialog->text().contains(language == i18n::Language::Turkish
                    ? QStringLiteral("Amiral Battı") : QStringLiteral("Naval Battle")));
            if (!snapshotPrefix.isEmpty() && language == i18n::Language::Turkish)
                CHECK(dialog->grab().save(snapshotPrefix + "-about.png"));
            dialog->accept();
        });
        about->trigger();
        CHECK(seen);
        CHECK(window.windowTitle() == (language == i18n::Language::Turkish
                ? QStringLiteral("Amiral Battı") : QStringLiteral("Naval Battle")));
        // Editing layout did not replace the real menu and log; a larger
        // client immediately allocates extra pixels to the same square grids.
        window.resize(1100,740);
        verifyLayout(window,false,460);
        if (!snapshotPrefix.isEmpty() && language == i18n::Language::Turkish)
            CHECK(window.grab().save(snapshotPrefix + "-large.png"));
        window.close();
    }
}

} // namespace

int main(int argc,char **argv)
{
    QApplication app(argc,argv);
    // The exact pixel-budget regression is a simulation, not a claim that
    // every system theme or font scaling setting uses identical pixels.
    // Normalize only the offscreen test style and font. The real application
    // still uses its native style and the user's system font.
    if (QGuiApplication::platformName() == QStringLiteral("offscreen")) {
        QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
        QFont font = app.font();
        font.setPixelSize(12);
        app.setFont(font);
    }
    QApplication::setQuitOnLastWindowClosed(false);
    QCoreApplication::setApplicationVersion(QStringLiteral(BATTLESHIPS_VERSION));
    QTemporaryDir directory;
    if (!directory.isValid()) return EXIT_FAILURE;
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,directory.path());
    const auto args = app.arguments();
    requireVga = args.contains(QStringLiteral("--vga"));
    const int snapshot = args.indexOf(QStringLiteral("--snapshot-prefix"));
    if (snapshot >= 0 && snapshot+1 < args.size()) snapshotPrefix = args.at(snapshot+1);
    Runner runner;
    runner.runCase("VGA layout, ship placement, actual battle and bilingual credits",testCompact);
    const auto result=runner.summary();
    std::cout << result.checks << " checks; " << result.failures << " failures\n";
    return result.failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
