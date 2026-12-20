#include "mainwindow.h"
#include "heatmapdialog.h"
#include "localization.h"
#include "gui_test_support.h"
#include "test_support.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>

#include <cstdlib>
#include <iostream>

namespace {
using namespace battleships;
using namespace battleships::tests;
using namespace battleships::i18n;
QString snapshotPath;

/** @brief Verify catalog consistency, UTF-8 text, and preference persistence. */
void testCatalogs()
{
    CHECK(catalogsValid());
    const auto ids = messageIds();
    CHECK(ids.size() == 132);
    for (const auto &id : ids) {
        const auto key = id.toLatin1();
        CHECK(text(Language::English, key.constData()) != id);
        CHECK(text(Language::Turkish, key.constData()) != id);
        CHECK(!text(Language::English, key.constData()).isEmpty());
        CHECK(!text(Language::Turkish, key.constData()).isEmpty());
    }
    CHECK(text(Language::Turkish, "ship.carrier") == QStringLiteral("Uçak gemisi"));
    CHECK(text(Language::Turkish, "cell.hit") == QStringLiteral("İsabet"));
    CHECK(text(Language::Turkish, "deployment.progress").arg(2).arg(5)
        == QStringLiteral("Filonuzu yerleştirin — 5 gemiden 2 tanesi yerleştirildi"));
    CHECK(loadPreferredLanguage() == Language::English);
    setLanguage(Language::Turkish);
    REQUIRE(savePreferredLanguage());
    setLanguage(Language::English);
    CHECK(loadPreferredLanguage() == Language::Turkish);
    setLanguage(loadPreferredLanguage());
    MainWindow reopened(1, 2, 0);
    CHECK(reopened.windowTitle() == QStringLiteral("Deniz Savaşı"));
    auto *turkish = reopened.findChild<QAction *>("turkishLanguageAction");
    REQUIRE(turkish);
    CHECK(turkish->isChecked());
    setLanguage(Language::English);
    REQUIRE(savePreferredLanguage());
    CHECK(loadPreferredLanguage() == Language::English);
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
        QStringLiteral("NavalBattle"), QStringLiteral("battleships"));
    settings.setValue(QStringLiteral("interface/language"), QStringLiteral("unknown"));
    settings.sync();
    CHECK(loadPreferredLanguage() == Language::English);
}

/** @brief Wait for the real single-shot computer timer to complete a turn. */
void awaitMoves(const QPlainTextEdit &log, int expected)
{
    QElapsedTimer elapsed;
    elapsed.start();
    while (log.blockCount() < expected && elapsed.elapsed() < 3000) {
        QApplication::processEvents();
        QThread::msleep(1);
    }
    CHECK(log.blockCount() == expected);
}

/** @brief Exercise live bilingual deployment, combat, inspector and modal dialogs. */
void testLiveLanguage()
{
    setLanguage(Language::English);
    MainWindow window(1010, 2010, 120);
    window.show();
    QApplication::processEvents();
    auto *en = window.findChild<QAction *>("englishLanguageAction");
    auto *tr = window.findChild<QAction *>("turkishLanguageAction");
    auto *hard = window.findChild<QAction *>("hardDifficultyAction");
    auto *autoPlace = window.findChild<QPushButton *>("autoPlaceButton");
    auto *start = window.findChild<QPushButton *>("startBattleButton");
    auto *own = window.findChild<BoardWidget *>("humanBoard");
    auto *enemy = window.findChild<BoardWidget *>("enemyBoard");
    auto *phase = window.findChild<QLabel *>("phaseLabel");
    auto *ship = window.findChild<QComboBox *>("shipSelector");
    auto *log = window.findChild<QPlainTextEdit *>("battleLog");
    auto *heatmap = window.findChild<QAction *>("heatmapAction");
    auto *timer = window.findChild<QTimer *>("computerTurnTimer");
    auto *dialog = window.findChild<HeatmapDialog *>("heatmapDialog");
    auto *newGame = window.findChild<QAction *>("newGameAction");
    auto *rules = window.findChild<QAction *>("rulesAction");
    REQUIRE(en && tr && hard && autoPlace && start && own && enemy && phase
        && ship && log && heatmap && timer && dialog && newGame && rules);
    CHECK(en->isChecked() && !tr->isChecked());
    hard->trigger();
    autoPlace->click();
    REQUIRE(start->isEnabled());
    const auto deployed = snapshot(*own);
    const auto selected = ship->currentIndex();
    tr->trigger();
    CHECK(tr->isChecked() && !en->isChecked() && hard->isChecked());
    CHECK(window.windowTitle() == QStringLiteral("Deniz Savaşı"));
    CHECK(window.findChild<QMenu *>("settingsMenu")->title() == QStringLiteral("&Ayarlar"));
    CHECK(window.findChild<QMenu *>("languageMenu")->title() == QStringLiteral("&Dil"));
    CHECK(hard->text() == QStringLiteral("Zor"));
    CHECK(start->text() == QStringLiteral("Savaşı Başlat"));
    CHECK(ship->itemText(0).contains(QStringLiteral("Uçak gemisi")));
    CHECK(snapshot(*own) == deployed && ship->currentIndex() == selected);
    CHECK(start->isEnabled() && !heatmap->isEnabled());
    CHECK(loadPreferredLanguage() == Language::Turkish);
    en->trigger();
    CHECK(window.windowTitle() == QStringLiteral("Naval Battle"));
    CHECK(snapshot(*own) == deployed && ship->currentIndex() == selected);
    start->click();
    REQUIRE(heatmap->isEnabled());
    heatmap->trigger();
    QApplication::processEvents();
    REQUIRE(dialog->isVisible());
    auto *table = dialog->findChild<QTableWidget *>("heatmapGrid");
    auto *mode = dialog->findChild<QComboBox *>("heatmapScoreMode");
    auto *observation = dialog->findChild<QComboBox *>("heatmapSnapshot");
    auto *buttons = dialog->findChild<QDialogButtonBox *>("heatmapButtons");
    REQUIRE(table && mode && observation && buttons);
    clickCell(*enemy, {0, 0});
    REQUIRE(timer->isActive());
    // Retranslation must not cancel or restart the already-scheduled response.
    const int remaining = timer->remainingTime();
    tr->trigger();
    CHECK(timer->isActive() && timer->remainingTime() <= remaining);
    CHECK(log->toPlainText().startsWith(QStringLiteral("1. Siz → A1:")));
    CHECK(phase->text().contains(QStringLiteral("Bilgisayarın sırası")));
    awaitMoves(*log, 2);
    CHECK(log->toPlainText().contains(QStringLiteral("2. Bilgisayar")));
    CHECK(!timer->isActive() && !hard->isEnabled() && tr->isEnabled());
    CHECK(dialog->windowTitle() == QStringLiteral("Zor yapay zekâ — hedefleme ısı haritası"));
    CHECK(buttons->button(QDialogButtonBox::Close)->text() == QStringLiteral("Kapat"));
    observation->setCurrentIndex(1);
    mode->setCurrentIndex(1);
    const auto ownCells = snapshot(*own);
    const auto enemyCells = snapshot(*enemy);
    const auto turkishLog = log->toPlainText();
    QStringList scoreCells;
    for (int r = 0; r < 10; ++r) {
        for (int c = 0; c < 10; ++c) {
            scoreCells.append(table->item(r,c)->text());
        }
    }
    en->trigger();
    CHECK(log->toPlainText().startsWith(QStringLiteral("1. You → A1:")));
    CHECK(log->toPlainText().contains(QStringLiteral("2. Computer")));
    CHECK(log->blockCount() == 2);
    CHECK(ownCells == snapshot(*own) && enemyCells == snapshot(*enemy));
    CHECK(observation->currentIndex() == 1 && mode->currentIndex() == 1);
    CHECK(dialog->windowTitle() == QStringLiteral("Hard AI — targeting heatmap"));
    for (int r = 0; r < 10; ++r) {
        for (int c = 0; c < 10; ++c) {
            CHECK(scoreCells.at(r * 10 + c) == table->item(r,c)->text());
        }
    }
    tr->trigger();
    CHECK(log->toPlainText() == turkishLog);
    CHECK(!timer->isActive() && heatmap->isEnabled());
    CHECK(enemy->cellDescription({9,9}) == text("cell.unknown"));
    observation->setCurrentIndex(0);
    bool foundShot = false;
    for (int r = 0; r < 10; ++r) {
        for (int c = 0; c < 10; ++c) {
            const auto value = table->item(r,c)->text();
            if (value == QStringLiteral("I") || value == QStringLiteral("V")) {
                foundShot = true;
                CHECK(table->item(r,c)->toolTip().contains(QStringLiteral("Daha önce")));
            }
        }
    }
    CHECK(foundShot);
    if (!snapshotPath.isEmpty()) {
        QApplication::processEvents();
        CHECK(window.grab().save(snapshotPath));
    }
    dialog->close();
    bool sawRules = false;
    QTimer::singleShot(0, [&] {
        auto *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!message) { return; }
        sawRules = message->windowTitle() == QStringLiteral("Oyun kuralları")
            && message->text().contains(QStringLiteral("10 × 10"))
            && message->button(QMessageBox::Ok)->text() == QStringLiteral("Tamam");
        message->button(QMessageBox::Ok)->click();
    });
    rules->trigger();
    CHECK(sawRules);
    bool sawConfirmation = false;
    QTimer::singleShot(0, [&] {
        auto *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!message) { return; }
        sawConfirmation = message->windowTitle() == QStringLiteral("Yeni Oyun")
            && message->button(QMessageBox::Yes)->text() == QStringLiteral("&Evet")
            && message->button(QMessageBox::No)->text() == QStringLiteral("&Hayır");
        message->button(QMessageBox::No)->click();
    });
    newGame->trigger();
    CHECK(sawConfirmation && log->toPlainText() == turkishLog);
    CHECK(snapshot(*own) == ownCells && snapshot(*enemy) == enemyCells);
}

} // namespace

/** @brief Run native offscreen GUI tests using a temporary preference directory. */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    QTemporaryDir settings;
    if (!settings.isValid()) {
        return EXIT_FAILURE;
    }
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    const auto args = app.arguments();
    if (args.size() == 3 && args.at(1) == "--snapshot") {
        snapshotPath = args.at(2);
    } else if (args.size() != 1) {
        return EXIT_FAILURE;
    }
    Runner runner;
    runner.runCase("stage10a.catalogs_and_preferences", testCatalogs);
    runner.runCase("stage10a.live_language", testLiveLanguage);
    const auto result = runner.summary();
    std::cout << "i18n GUI summary: " << result.cases << " cases, "
        << result.failedCases << " failed cases, " << result.checks
        << " checks, " << result.failures << " failures\n";
    return result.failures == 0 && result.failedCases == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
