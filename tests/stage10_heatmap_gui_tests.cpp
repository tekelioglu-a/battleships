#include "mainwindow.h"
#include "heatmapdialog.h"
#include "gui_test_support.h"
#include "test_fixtures.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QThread>
#include <QTimer>

#include <cstdlib>
#include <iostream>

namespace {

using namespace battleships;
using namespace battleships::tests;
QString snapshotPath;

/**
 * @brief Wait for the expected number of accepted moves, with a bounded timeout.
 * @param log Real battle history widget.
 * @param expected Expected accepted shot count.
 */
void awaitMoves(const QPlainTextEdit &log, std::size_t expected)
{
    QElapsedTimer elapsed;
    elapsed.start();
    while (static_cast<std::size_t>(log.blockCount()) < expected && elapsed.elapsed() < 2000) {
        QApplication::processEvents();
        QThread::msleep(1);
    }
    CHECK(static_cast<std::size_t>(log.blockCount()) == expected);
}

/**
 * @brief Compare actual rendered table labels to the selected reference heatmap.
 * @param table Production inspector table.
 * @param view Independently maintained public observation.
 * @param scores Particular score grid the inspector should display.
 * @param chosen Target to mark only in the pre-shot snapshot.
 */
void verifyTable(const QTableWidget &table, const TargetingView &view,
                 const TargetScores &scores, std::optional<Coordinate> chosen = {})
{
    CHECK(table.rowCount() == 10 && table.columnCount() == 10);
    for (int row = 0; row < 10; ++row) {
        for (int col = 0; col < 10; ++col) {
            const auto item = table.item(row, col);
            REQUIRE(item);
            const auto state = view.cells[row][col];
            QString expected;
            if (state == TargetCellState::Unknown) {
                expected = QString::number(scores[row][col]);
                if (chosen == Coordinate{row,col}) {
                    expected += QStringLiteral(" *");
                }
                CHECK(item->toolTip().contains("All:"));
            } else {
                expected = state == TargetCellState::Miss ? "M"
                    : state == TargetCellState::Hit ? "H" : "S";
            }
            CHECK(item->text() == expected);
        }
    }
}

/**
 * @brief Run a Hard game through actual Qt controls and inspect real scores.
 * Toggle every display map without consuming target RNG, compare every
 * accepted computer decision to an independent seeded reference game,
 * and verify stale snapshots are erased on reset.
 */
void testLiveInspector()
{
    constexpr unsigned placementSeed = 1010, targetSeed = 2010;
    MainWindow window(placementSeed, targetSeed, 0);
    window.show();
    QApplication::processEvents();
    auto *action = window.findChild<QAction *>("heatmapAction");
    auto *hard = window.findChild<QAction *>("hardDifficultyAction");
    auto *automatic = window.findChild<QPushButton *>("autoPlaceButton");
    auto *start = window.findChild<QPushButton *>("startBattleButton");
    auto *enemy = window.findChild<BoardWidget *>("enemyBoard");
    auto *newGame = window.findChild<QAction *>("newGameAction");
    auto *log = window.findChild<QPlainTextEdit *>("battleLog");
    auto *dialog = window.findChild<HeatmapDialog *>("heatmapDialog");
    REQUIRE(action && hard && automatic && start && enemy && newGame && log && dialog);
    CHECK(!action->isEnabled() && !dialog->isVisible());
    hard->trigger();
    CHECK(hard->isChecked() && !action->isEnabled());
    automatic->click();
    REQUIRE(start->isEnabled());
    start->click();
    REQUIRE(action->isEnabled());
    action->trigger();
    QApplication::processEvents();
    CHECK(dialog->isVisible() && !dialog->isModal());

    auto *table = dialog->findChild<QTableWidget *>("heatmapGrid");
    auto *snapshot = dialog->findChild<QComboBox *>("heatmapSnapshot");
    auto *mode = dialog->findChild<QComboBox *>("heatmapScoreMode");
    auto *selected = dialog->findChild<QLabel *>("heatmapSelection");
    auto *summary = dialog->findChild<QLabel *>("heatmapSummary");
    REQUIRE(table && snapshot && mode && selected && summary);
    CHECK(summary->text().contains("760"));
    CHECK(table->item(0,0)->text() == "10" && table->item(4,4)->text() == "34");
    CHECK(table->item(0,0)->background().color() != table->item(4,4)->background().color());
    snapshot->setCurrentIndex(1);
    CHECK(table->item(4,4)->text() == QStringLiteral("—")); // No prior shot yet.
    snapshot->setCurrentIndex(0);

    GameEngine reference;
    std::mt19937 placement(placementSeed), targeting(targetSeed);
    REQUIRE(reference.autoDeployFleet(PlayerSide::Human, placement));
    REQUIRE(reference.autoDeployFleet(PlayerSide::Computer, placement));
    REQUIRE(reference.startBattle() == StartResult::Started);
    const PlacementStrategy strategy;
    bool saved = false, sawHitSupport = false;
    // Target water on the separate test-owned enemy board to prolong the
    // deterministic game; production controls never see that private geometry.
    int rounds = 0;
    for (int row = 0; row < 10 && reference.phase() == GamePhase::Battle && rounds < 32; ++row) {
        for (int col = 0; col < 10 && reference.phase() == GamePhase::Battle && rounds < 32; ++col) {
            const Coordinate human{row,col};
            if (reference.boardForOwner(PlayerSide::Computer)->shipAt(human)) {
                continue;
            }
            const auto before = reference.targetingView(PlayerSide::Computer);
            REQUIRE(before);
            const auto analysis = strategy.scorePlacements(*before);
            // Reference uses the exact active map and the same initial seed.
            const auto target = strategy.selectTarget(*before, targeting);
            REQUIRE(target);
            REQUIRE(reference.fire(PlayerSide::Human, human).accepted());
            clickCell(*enemy, human);
            REQUIRE(reference.fire(PlayerSide::Computer, *target).accepted());
            awaitMoves(*log, reference.shotCount());
            CHECK(log->toPlainText().section('\n', -1).contains(
                BoardWidget::coordinateLabel(*target)));
            ++rounds;

            snapshot->setCurrentIndex(1);
            mode->setCurrentIndex(0);
            verifyTable(*table, *before, analysis.activeScores(), target);
            CHECK(selected->text().contains(BoardWidget::coordinateLabel(*target)));
            mode->setCurrentIndex(1);
            verifyTable(*table, *before, analysis.all, target);
            mode->setCurrentIndex(2);
            verifyTable(*table, *before, analysis.followingHit, target);
            if (analysis.usesHitSupport()) {
                sawHitSupport = true;
                if (!saved && !snapshotPath.isEmpty()) {
                    mode->setCurrentIndex(0);
                    QApplication::processEvents();
                    CHECK(dialog->grab().save(snapshotPath));
                    saved = true;
                }
            }
            snapshot->setCurrentIndex(0);
            mode->setCurrentIndex(0);
            const auto now = reference.targetingView(PlayerSide::Computer);
            REQUIRE(now);
            const auto updated = strategy.scorePlacements(*now);
            verifyTable(*table, *now, updated.activeScores());

            // Closing the modeless window must not change or pause gameplay.
            if (rounds == 2) {
                dialog->close();
                CHECK(!dialog->isVisible());
                action->trigger();
                QApplication::processEvents();
                CHECK(dialog->isVisible());
                verifyTable(*table, *now, updated.activeScores());
            }
        }
    }
    CHECK(rounds > 2 && sawHitSupport);
    if (!snapshotPath.isEmpty()) {
        CHECK(saved);
    }

    // Confirm a New Game request, which discards live and historical observations.
    if (reference.phase() == GamePhase::Battle) {
        QTimer::singleShot(0, [] {
            auto *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (message && message->button(QMessageBox::Yes)) {
                message->button(QMessageBox::Yes)->click();
            }
        });
    }
    newGame->trigger();
    CHECK(!dialog->isVisible() && !action->isEnabled());
    CHECK(table->item(4,4)->text() == QStringLiteral("—"));
    CHECK(selected->text().isEmpty());
}

/**
 * @brief Ensure non-Hard battles cannot present an inaccurate Hard analysis.
 */
void testAvailability()
{
    MainWindow window(42, 43, 0);
    auto *action = window.findChild<QAction *>("heatmapAction");
    auto *automatic = window.findChild<QPushButton *>("autoPlaceButton");
    auto *start = window.findChild<QPushButton *>("startBattleButton");
    REQUIRE(action && automatic && start);
    CHECK(!action->isEnabled());
    automatic->click();
    start->click(); // Default Medium.
    CHECK(!action->isEnabled());
}

} // namespace

/**
 * @brief Execute actual offscreen Qt tests, with an optional screenshot.
 * @param argc Argument count.
 * @param argv Optional --snapshot PATH.
 * @return Success only when all assertions pass.
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    const auto args = app.arguments();
    if (args.size() == 3 && args.at(1) == "--snapshot") {
        snapshotPath = args.at(2);
    } else if (args.size() != 1) {
        std::cerr << "Usage: battleships_heatmap_tests [--snapshot PATH]\n";
        return EXIT_FAILURE;
    }
    Runner runner;
    runner.runCase("stage10.live_inspector", testLiveInspector);
    runner.runCase("stage10.availability", testAvailability);
    const auto result = runner.summary();
    std::cout << "Heatmap GUI summary: " << result.cases << " cases, "
              << result.failedCases << " failed cases, " << result.checks
              << " checks, " << result.failures << " failures\n";
    return result.failures == 0 && result.failedCases == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
