#include "mainwindow.h"
#include "gui_test_support.h"
#include "randomstrategy.h"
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
#include <QThread>
#include <QTimer>

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

using namespace battleships;
using namespace battleships::tests;
using DisplayCell = BoardWidget::DisplayCell;
QString screenshotPath;

/** @brief Stable object names for accessing genuine Qt controls, not private game state. */
struct Controls
{
    BoardWidget *own;
    BoardWidget *enemy;
    QPushButton *rotate;
    QPushButton *automatic;
    QPushButton *start;
    QLabel *phase;
    QLabel *counts;
    QPlainTextEdit *log;
    QTimer *timer;
    QAction *newGame;

    /** @brief Resolve production controls. @param window Actual application window. */
    explicit Controls(MainWindow &window)
        : own(window.findChild<BoardWidget *>("humanBoard")),
          enemy(window.findChild<BoardWidget *>("enemyBoard")),
          rotate(window.findChild<QPushButton *>("rotateButton")),
          automatic(window.findChild<QPushButton *>("autoPlaceButton")),
          start(window.findChild<QPushButton *>("startBattleButton")),
          phase(window.findChild<QLabel *>("phaseLabel")),
          counts(window.findChild<QLabel *>("fleetCounts")),
          log(window.findChild<QPlainTextEdit *>("battleLog")),
          timer(window.findChild<QTimer *>("computerTurnTimer")),
          newGame(window.findChild<QAction *>("newGameAction"))
    {}

    /** @brief Check prerequisites. @return True when all named controls exist. */
    [[nodiscard]] bool valid() const
    {
        return own && enemy && rotate && automatic && start && phase && counts
            && log && timer && newGame;
    }

    /** @brief Count actual logged moves. @return Zero for an empty document. */
    [[nodiscard]] std::size_t logCount() const
    {
        return log->toPlainText().isEmpty() ? 0U : static_cast<std::size_t>(log->blockCount());
    }
};

/**
 * @brief Pump Qt events for a bounded period, including timer delivery.
 * @param milliseconds Minimum duration to process events.
 */
void pumpEvents(int milliseconds)
{
    QElapsedTimer elapsed;
    elapsed.start();
    do {
        QApplication::processEvents();
        QThread::msleep(1);
    } while (elapsed.elapsed() < milliseconds);
}

/**
 * @brief Wait for exactly one expected log length, with a bounded timeout.
 * @param c Actual window controls.
 * @param count Expected accepted shots.
 */
void awaitLog(const Controls &c, std::size_t count)
{
    QElapsedTimer elapsed;
    elapsed.start();
    while (c.logCount() < count && elapsed.elapsed() < 2000) {
        pumpEvents(1);
    }
    CHECK(c.logCount() == count);
}

/**
 * @brief Map independent reference owner states to expected GUI cells.
 * @param state Owner state. @return Expected displayed state.
 */
DisplayCell expectedDisplay(CellState state)
{
    switch (state) {
    case CellState::Water: return DisplayCell::Water;
    case CellState::Ship: return DisplayCell::Ship;
    case CellState::Miss: return DisplayCell::Miss;
    case CellState::Hit: return DisplayCell::Hit;
    case CellState::Sunk: return DisplayCell::Sunk;
    }
    return DisplayCell::Unknown;
}

/**
 * @brief Map public target observations to expected GUI cells.
 * @param state Public state. @return Expected displayed state.
 */
DisplayCell expectedDisplay(TargetCellState state)
{
    switch (state) {
    case TargetCellState::Unknown: return DisplayCell::Unknown;
    case TargetCellState::Miss: return DisplayCell::Miss;
    case TargetCellState::Hit: return DisplayCell::Hit;
    case TargetCellState::Sunk: return DisplayCell::Sunk;
    }
    return DisplayCell::Unknown;
}

/**
 * @brief Compare every displayed square with an independently driven reference engine.
 * @param c Live controls. @param reference Test-owned reference, never shared with GUI.
 */
void checkBoards(const Controls &c, const GameEngine &reference)
{
    const auto *own = reference.boardForOwner(PlayerSide::Human);
    const auto *enemy = reference.boardForOwner(PlayerSide::Computer);
    const auto view = reference.targetingView(PlayerSide::Human);
    REQUIRE(own && enemy && view);
    const bool finished = reference.phase() == GamePhase::Finished;
    for (int row = 0; row < 10; ++row) {
        for (int col = 0; col < 10; ++col) {
            Coordinate p{row, col};
            CHECK(c.own->displayedCell(p) == expectedDisplay(*own->cellState(p)));
            CHECK(c.enemy->displayedCell(p) == (finished
                ? expectedDisplay(*enemy->cellState(p)) : expectedDisplay(view->cells[row][col])));
        }
    }
    CHECK(c.own->visibleShipCount() == 5U);
    CHECK(c.enemy->visibleShipCount() == (finished ? 5U : 5U - enemy->remainingShipCount()));
    CHECK(c.counts->text().contains(QStringLiteral("Your ships remaining: %1").arg(own->remainingShipCount())));
    CHECK(c.counts->text().contains(QStringLiteral("Enemy ships remaining: %1").arg(enemy->remainingShipCount())));
    CHECK(c.logCount() == reference.shotCount());
}

/**
 * @brief Check last log entry is chronological and contains the correct public outcome.
 * @param c Live controls. @param reference Test-owned game.
 */
void checkLastLog(const Controls &c, const GameEngine &reference)
{
    const auto count = reference.shotCount();
    REQUIRE(count > 0U);
    const auto last = reference.historyAt(count - 1U);
    REQUIRE(last);
    const QString actor = last->attacker == PlayerSide::Human ? "You" : "Computer";
    const auto prefix = QStringLiteral("%1. %2 → %3: ").arg(count).arg(actor, BoardWidget::coordinateLabel(last->target));
    const QString line = c.log->toPlainText().section('\n', -1);
    CHECK(line.startsWith(prefix));
    switch (last->report.outcome) {
    case ShotOutcome::Miss: CHECK(line.contains("Miss")); break;
    case ShotOutcome::Hit: CHECK(line.contains("Hit")); break;
    case ShotOutcome::Sunk:
        CHECK(line.contains("Sunk"));
        REQUIRE(last->report.sunkShip);
        CHECK(line.contains(QString::number(last->report.sunkShip->length())));
        break;
    default: CHECK(false); break;
    }
}

/**
 * @brief Find a seed allowing a computer win in a water-first human game.
 * @return Seed with all human ship squares targeted before the 100th shot.
 * Distribution implementation may differ across native standard libraries.
 */
std::optional<unsigned> winningSeed()
{
    RandomStrategy strategy;
    for (unsigned seed = 0; seed < 64; ++seed) {
        std::mt19937 rng(seed);
        TargetingView view{};
        int occupied = 0;
        for (int shot = 0; shot < 99; ++shot) {
            const auto target = strategy.selectTarget(view, rng);
            if (!target) {
                break;
            }
            view.cells[target->row][target->column] = TargetCellState::Miss;
            if (expectedShip(fleetA, *target) && ++occupied == 17) {
                return seed;
            }
        }
    }
    return std::nullopt;
}

/**
 * @brief Drive a full live game with a guaranteed chosen winner.
 * @param humanWins Ship-first target order wins for human; water-first loses.
 * The test deliberately knows the opponent layout; production GUI and AI do not.
 */
void playGame(bool humanWins)
{
    constexpr unsigned placementSeed = 808;
    const auto seed = winningSeed();
    REQUIRE(seed);
    MainWindow window(placementSeed, *seed, 0);
    window.show();
    QApplication::processEvents();
    Controls c(window);
    REQUIRE(c.valid());

    // Manually deploy the reference layout without consuming placement randomness.
    for (const auto &ship : fleetA) {
        if (ship.orientation == Orientation::Vertical) {
            c.rotate->click();
        }
        clickCell(*c.own, ship.origin);
    }
    REQUIRE(c.start->isEnabled());
    c.start->click();
    CHECK(c.phase->text().contains("Your turn"));
    CHECK(!c.timer->isActive());

    GameEngine reference;
    std::mt19937 placement(placementSeed), targeting(*seed);
    deploy(reference, PlayerSide::Human, fleetA);
    REQUIRE(reference.autoDeployFleet(PlayerSide::Computer, placement));
    REQUIRE(reference.startBattle() == StartResult::Started);
    checkBoards(c, reference);
    std::vector<Coordinate> targets;
    // Reference-only geometry determines a controlled winner, not AI choices.
    for (bool occupied : {humanWins, !humanWins}) {
        for (int row = 0; row < 10; ++row) {
            for (int col = 0; col < 10; ++col) {
                if ((reference.boardForOwner(PlayerSide::Computer)->shipAt({row, col}) != nullptr) == occupied) {
                    targets.push_back({row, col});
                }
            }
        }
    }
    const RandomStrategy strategy;
    for (const auto target : targets) {
        REQUIRE(reference.phase() == GamePhase::Battle);
        const auto ownerBefore = snapshot(*c.own);
        clickCell(*c.own, {0, 0}); // Owner board is read-only during battle.
        CHECK(snapshot(*c.own) == ownerBefore);
        CHECK(c.logCount() == reference.shotCount());
        REQUIRE(reference.fire(PlayerSide::Human, target).accepted());
        clickCell(*c.enemy, target);
        checkBoards(c, reference);
        checkLastLog(c, reference);
        if (reference.phase() == GamePhase::Finished) {
            break;
        }

        CHECK(c.timer->isActive());
        CHECK(c.phase->text().contains("Computer's turn"));
        // Reject an as-yet unknown click while the response is pending.
        const auto unknown = std::find_if(targets.begin(), targets.end(), [&](Coordinate p) {
            return reference.targetingView(PlayerSide::Human)->cells[p.row][p.column] == TargetCellState::Unknown;
        });
        REQUIRE(unknown != targets.end());
        clickCell(*c.enemy, *unknown);
        CHECK(c.logCount() == reference.shotCount());
        CHECK(c.timer->isActive());
        const auto computerTarget = strategy.selectTarget(*reference.targetingView(PlayerSide::Computer), targeting);
        REQUIRE(computerTarget);
        REQUIRE(reference.fire(PlayerSide::Computer, *computerTarget).accepted());
        awaitLog(c, reference.shotCount());
        checkBoards(c, reference);
        checkLastLog(c, reference);
        CHECK(!c.timer->isActive());
        if (reference.phase() == GamePhase::Finished) {
            break;
        }
        CHECK(c.phase->text().contains("Your turn"));
        // Same coordinate on the next human turn is a rejected repeat.
        clickCell(*c.enemy, target);
        CHECK(c.logCount() == reference.shotCount());
        CHECK(!c.timer->isActive());
        CHECK(c.phase->text().contains("Your turn"));
        if (humanWins && reference.shotCount() == 20U && !screenshotPath.isEmpty()) {
            QApplication::processEvents();
            CHECK(window.grab().save(screenshotPath));
        }
    }

    CHECK(reference.phase() == GamePhase::Finished);
    CHECK(reference.winner() == (humanWins ? PlayerSide::Human : PlayerSide::Computer));
    CHECK(c.phase->text().contains(humanWins ? "Victory" : "Defeat"));
    const auto own = snapshot(*c.own), enemy = snapshot(*c.enemy);
    const auto count = c.logCount();
    clickCell(*c.enemy, {0, 0});
    clickCell(*c.own, {0, 0});
    pumpEvents(10);
    CHECK(c.logCount() == count && !c.timer->isActive());
    CHECK(snapshot(*c.own) == own && snapshot(*c.enemy) == enemy);
    // Finished games do not ask for discard confirmation.
    c.newGame->trigger();
    CHECK(c.logCount() == 0U && c.own->visibleShipCount() == 0U && c.enemy->visibleShipCount() == 0U);
    CHECK(!c.start->isEnabled() && c.automatic->isEnabled());
    CHECK(c.phase->text().contains("Deploy"));
}

/** @brief Run the guaranteed human victory scenario. */
void testHumanVictory() { playGame(true); }

/** @brief Run the guaranteed computer victory scenario. */
void testComputerVictory() { playGame(false); }

/**
 * @brief Verify modal cancellation, accepted reset and shutdown invalidate old turns.
 * The real timer is delayed so the confirmation dialog's nested loop would fire
 * it if New Game failed to stop it. Wait beyond its previous deadline in-dialog.
 */
void testTimerLifecycle()
{
    constexpr int delay = 80;
    MainWindow window(818, 819, delay);
    window.show();
    QApplication::processEvents();
    Controls c(window);
    REQUIRE(c.valid());
    c.automatic->click();
    c.start->click();
    clickCell(*c.enemy, {0, 0});
    REQUIRE(c.timer->isActive() && c.logCount() == 1U);

    QTimer::singleShot(delay * 2, [&] {
        CHECK(!c.timer->isActive() && c.logCount() == 1U);
        auto *dialog = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (dialog && dialog->button(QMessageBox::No)) {
            dialog->button(QMessageBox::No)->click();
        } else {
            CHECK(false);
        }
    });
    c.newGame->trigger();
    CHECK(c.timer->isActive() && c.logCount() == 1U);
    awaitLog(c, 2U);
    pumpEvents(delay * 2);
    CHECK(c.logCount() == 2U && !c.timer->isActive());
    CHECK(c.phase->text().contains("Your turn"));

    clickCell(*c.enemy, {0, 1});
    REQUIRE(c.timer->isActive() && c.logCount() == 3U);
    QTimer::singleShot(delay * 2, [&] {
        CHECK(!c.timer->isActive() && c.logCount() == 3U);
        auto *dialog = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (dialog && dialog->button(QMessageBox::Yes)) {
            dialog->button(QMessageBox::Yes)->click();
        } else {
            CHECK(false);
        }
    });
    c.newGame->trigger();
    pumpEvents(delay * 2);
    CHECK(c.logCount() == 0U && !c.timer->isActive());
    CHECK(c.own->visibleShipCount() == 0U && c.enemy->visibleShipCount() == 0U);
    CHECK(c.phase->text().contains("Deploy"));

    c.automatic->click();
    c.start->click();
    clickCell(*c.enemy, {0, 0});
    REQUIRE(c.timer->isActive() && c.logCount() == 1U);
    window.close();
    pumpEvents(delay * 2);
    CHECK(c.logCount() == 1U && !c.timer->isActive());
}

} // namespace

/**
 * @brief Run actual widgets under Qt's offscreen platform.
 * @param argc Argument count. @param argv Optional --snapshot PATH.
 * @return Success only if every case passes.
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    const auto args = app.arguments();
    if (args.size() == 3 && args.at(1) == "--snapshot") {
        screenshotPath = args.at(2);
    } else if (args.size() != 1) {
        std::cerr << "Usage: battleships_combat_tests [--snapshot PATH]\n";
        return EXIT_FAILURE;
    }
    Runner runner;
    runner.runCase("stage08.human_victory", testHumanVictory);
    runner.runCase("stage08.computer_victory", testComputerVictory);
    runner.runCase("stage08.timer_lifecycle", testTimerLifecycle);
    const auto result = runner.summary();
    std::cout << "Combat GUI summary: " << result.cases << " cases, "
              << result.failedCases << " failed cases, " << result.checks << " checks, "
              << result.failures << " failures\n";
    return result.failures == 0 && result.failedCases == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
