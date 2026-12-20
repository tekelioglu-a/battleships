#include "mainwindow.h"
#include "gui_test_support.h"
#include "test_support.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QStringList>
#include <QTimer>

#include <array>
#include <cstdlib>
#include <iostream>

namespace {

using namespace battleships;
using namespace battleships::tests;
using DisplayCell = BoardWidget::DisplayCell;

/** @brief Locate all interactive controls by stable names, not translated text. */
struct Controls
{
    BoardWidget *human;
    BoardWidget *enemy;
    QComboBox *ship;
    QLabel *orientation;
    QLabel *phase;
    QPushButton *rotate;
    QPushButton *remove;
    QPushButton *automatic;
    QPushButton *clear;
    QPushButton *start;
    QAction *newGame;

    /**
     * @brief Resolve the actual production window's control instances.
     * @param window MainWindow under test.
     */
    explicit Controls(MainWindow &window)
        : human(window.findChild<BoardWidget *>(QStringLiteral("humanBoard"))),
          enemy(window.findChild<BoardWidget *>(QStringLiteral("enemyBoard"))),
          ship(window.findChild<QComboBox *>(QStringLiteral("shipSelector"))),
          orientation(window.findChild<QLabel *>(QStringLiteral("orientationLabel"))),
          phase(window.findChild<QLabel *>(QStringLiteral("phaseLabel"))),
          rotate(window.findChild<QPushButton *>(QStringLiteral("rotateButton"))),
          remove(window.findChild<QPushButton *>(QStringLiteral("removeButton"))),
          automatic(window.findChild<QPushButton *>(QStringLiteral("autoPlaceButton"))),
          clear(window.findChild<QPushButton *>(QStringLiteral("clearFleetButton"))),
          start(window.findChild<QPushButton *>(QStringLiteral("startBattleButton"))),
          newGame(window.findChild<QAction *>(QStringLiteral("newGameAction")))
    {
    }

    /**
     * @brief Check all required controls exist before test dereferencing.
     * @return True if all controls were found.
     */
    [[nodiscard]] bool valid() const
    {
        return human && enemy && ship && orientation && phase && rotate && remove
            && automatic && clear && start && newGame;
    }
};

/**
 * @brief Drive the genuine widget's mouse hover event.
 * @param board Board receiving the event.
 * @param p Valid coordinate.
 */
void hover(BoardWidget &board, Coordinate p)
{
    sendMouse(board, QEvent::MouseMove, QRectF(board.cellRect(p)).center());
}

/**
 * @brief Drive the genuine widget's left-click event.
 * @param board Board receiving the event.
 * @param p Valid coordinate.
 */
void clickCell(BoardWidget &board, Coordinate p)
{
    sendMouse(board, QEvent::MouseButtonPress, QRectF(board.cellRect(p)).center(), Qt::LeftButton);
}

/**
 * @brief Capture all visible cells without inspecting the controller's game.
 * @param board Source widget.
 * @return Array of display states from every valid coordinate.
 */
std::array<DisplayCell, 100> snapshot(const BoardWidget &board)
{
    std::array<DisplayCell, 100> cells{};
    std::size_t i = 0;
    for (int row = 0; row < 10; ++row) {
        for (int column = 0; column < 10; ++column) {
            cells[i++] = board.displayedCell({row, column}).value_or(DisplayCell::Unknown);
        }
    }
    return cells;
}

/**
 * @brief Check exact ship-square count and absence of shots on owner snapshot.
 * @param board Owner board widget.
 * @param expectedShips Number of expected occupied squares.
 */
void checkWaterAndShips(const BoardWidget &board, int expectedShips)
{
    int occupied = 0;
    for (const auto state : snapshot(board)) {
        CHECK(state == DisplayCell::Water || state == DisplayCell::Ship);
        if (state == DisplayCell::Ship) {
            ++occupied;
        }
    }
    CHECK(occupied == expectedShips);
}

/**
 * @brief Verify full opponent concealment including no visible geometry.
 * @param board Enemy widget.
 */
void checkHidden(const BoardWidget &board)
{
    CHECK(board.visibleShipCount() == 0U);
    CHECK(!board.placementPreviewResult());
    for (const auto state : snapshot(board)) {
        CHECK(state == DisplayCell::Unknown);
    }
}

/**
 * @brief Verify invalid and valid previews, rotation, self-overlap moves and
 *        atomic failed moves through actual UI controls.
 */
void testPreviewAndReposition()
{
    MainWindow window;
    window.show();
    QApplication::processEvents();
    Controls c(window);
    REQUIRE(c.valid());
    CHECK(c.ship->count() == 5 && c.ship->currentIndex() == 0);
    CHECK(c.human->visibleShipCount() == 0U);
    CHECK(!c.start->isEnabled() && !c.remove->isEnabled() && !c.clear->isEnabled());
    CHECK(c.rotate->isEnabled() && c.automatic->isEnabled());

    const QImage plain = renderBoard(*c.human);
    hover(*c.human, {0, 8});
    CHECK(c.human->placementPreviewResult() == PlacementResult::OutOfBounds);
    CHECK(renderBoard(*c.human) != plain); // Actual clipped invalid overlay.
    const auto empty = snapshot(*c.human);
    clickCell(*c.human, {0, 8});
    CHECK(snapshot(*c.human) == empty);
    CHECK(c.human->visibleShipCount() == 0U);

    hover(*c.human, {1, 1});
    CHECK(c.human->placementPreviewResult() == PlacementResult::Success);
    const auto horizontal = renderBoard(*c.human);
    c.rotate->click();
    CHECK(c.orientation->text().contains(QStringLiteral("Vertical")));
    CHECK(c.human->placementPreviewResult() == PlacementResult::Success);
    CHECK(renderBoard(*c.human) != horizontal); // Ghost rotates, stored board does not.
    CHECK(snapshot(*c.human) == empty);
    clickCell(*c.human, {1, 1});
    CHECK(c.human->visibleShipCount() == 1U);
    CHECK(c.ship->currentIndex() == 1); // Next unplaced ship.
    CHECK(c.human->displayedCell({5, 1}) == DisplayCell::Ship);
    CHECK(c.human->displayedCell({1, 2}) == DisplayCell::Water);

    // The selected battleship cannot overlap the existing vertical carrier.
    hover(*c.human, {1, 1});
    CHECK(c.human->placementPreviewResult() == PlacementResult::Overlap);
    const auto one = snapshot(*c.human);
    clickCell(*c.human, {1, 1});
    CHECK(snapshot(*c.human) == one);
    CHECK(c.ship->currentIndex() == 1);
    clickCell(*c.human, {0, 4});
    CHECK(c.human->visibleShipCount() == 2U);

    // Choosing an already deployed ship permits moving relative to its old
    // cells; selecting it restores the current actual orientation.
    c.ship->setCurrentIndex(0);
    CHECK(c.orientation->text().contains(QStringLiteral("Vertical")));
    CHECK(c.remove->isEnabled());
    hover(*c.human, {2, 1});
    CHECK(c.human->placementPreviewResult() == PlacementResult::Success);
    clickCell(*c.human, {2, 1});
    CHECK(c.human->visibleShipCount() == 2U);
    CHECK(c.human->displayedCell({1, 1}) == DisplayCell::Water);
    CHECK(c.human->displayedCell({6, 1}) == DisplayCell::Ship);
    const auto moved = snapshot(*c.human);
    hover(*c.human, {9, 0});
    CHECK(c.human->placementPreviewResult() == PlacementResult::OutOfBounds);
    clickCell(*c.human, {9, 0});
    CHECK(snapshot(*c.human) == moved);
    c.rotate->click(); // Rotate proposal, not the committed vessel.
    CHECK(snapshot(*c.human) == moved);
    CHECK(c.human->visibleShipCount() == 2U);
    c.remove->click();
    CHECK(c.human->visibleShipCount() == 1U);
    CHECK(!c.remove->isEnabled());
    checkWaterAndShips(*c.human, 4);

    // No preview should survive leaving the owner board or switching to enemy.
    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(c.human, &leave);
    CHECK(!c.human->placementPreviewResult());
    const auto retained = snapshot(*c.human);
    hover(*c.enemy, {4, 4});
    clickCell(*c.enemy, {4, 4});
    CHECK(snapshot(*c.human) == retained);
    checkHidden(*c.enemy);
    c.clear->click();
    CHECK(c.human->visibleShipCount() == 0U);
    CHECK(!c.start->isEnabled() && !c.clear->isEnabled());
    CHECK(!c.human->placementPreviewResult());
}

/**
 * @brief Confirm a fully manual arrangement and verify the post-confirmation gate.
 */
void testManualConfirmation()
{
    MainWindow window;
    window.show();
    QApplication::processEvents();
    Controls c(window);
    REQUIRE(c.valid());
    // Fixture layout uses the existing touching-allowed fleet geometry.
    constexpr std::array<Coordinate, 5> starts{{{0, 0}, {0, 5}, {1, 0}, {2, 0}, {8, 9}}};
    constexpr std::array<int, 5> lengths{{5, 4, 3, 3, 2}};
    int placedSquares = 0;
    for (std::size_t i = 0; i < starts.size(); ++i) {
        CHECK(c.ship->currentIndex() == static_cast<int>(i));
        CHECK(!c.start->isEnabled());
        if (i >= 3) {
            c.rotate->click();
        }
        hover(*c.human, starts[i]);
        CHECK(c.human->placementPreviewResult() == PlacementResult::Success);
        clickCell(*c.human, starts[i]);
        placedSquares += lengths[i];
        CHECK(c.human->visibleShipCount() == i + 1U);
        checkWaterAndShips(*c.human, placedSquares);
    }
    CHECK(c.start->isEnabled());
    c.remove->click();
    CHECK(!c.start->isEnabled()); // Incomplete again.
    clickCell(*c.human, starts.back());
    CHECK(c.start->isEnabled());
    const auto complete = snapshot(*c.human);
    c.start->click();
    CHECK(c.phase->text().contains(QStringLiteral("Fleet confirmed")));
    CHECK(!c.start->isEnabled() && !c.ship->isEnabled() && !c.rotate->isEnabled());
    CHECK(!c.clear->isEnabled() && !c.automatic->isEnabled() && !c.remove->isEnabled());
    CHECK(snapshot(*c.human) == complete);
    CHECK(!c.human->placementPreviewResult());
    clickCell(*c.enemy, {0, 0});
    clickCell(*c.human, {0, 0});
    CHECK(snapshot(*c.human) == complete);
    checkHidden(*c.enemy);
}

/**
 * @brief Respond to the actual New Game confirmation in its nested event loop.
 * @param choice Button to activate.
 */
void answerNewGame(QMessageBox::StandardButton choice)
{
    QTimer::singleShot(0, [choice]() {
        auto *dialog = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (dialog && dialog->button(choice)) {
            dialog->button(choice)->click();
        }
    });
}

/** @brief Optional output for a real rendered deployment UI screenshot. */
QString screenshotPath;

/**
 * @brief Test automatic replacement, review/confirmation and New Game reset.
 */
void testAutomaticAndReset()
{
    MainWindow window;
    window.show();
    QApplication::processEvents();
    Controls c(window);
    REQUIRE(c.valid());
    clickCell(*c.human, {1, 1});
    CHECK(c.human->visibleShipCount() == 1U);
    c.automatic->click();
    CHECK(c.human->visibleShipCount() == 5U);
    CHECK(c.start->isEnabled());
    checkWaterAndShips(*c.human, 17);
    checkHidden(*c.enemy);

    // Request a second legal complete arrangement and inspect the preview.
    c.automatic->click();
    CHECK(c.human->visibleShipCount() == 5U);
    checkWaterAndShips(*c.human, 17);
    CHECK(c.ship->currentIndex() == 0);
    // A fixed invalid preview for the carrier, whatever its orientation.
    hover(*c.human, {9, 9});
    CHECK(c.human->placementPreviewResult() == PlacementResult::OutOfBounds);
    if (!screenshotPath.isEmpty()) {
        QApplication::processEvents();
        CHECK(window.grab().save(screenshotPath));
    }

    const auto original = snapshot(*c.human);
    answerNewGame(QMessageBox::No);
    c.newGame->trigger();
    CHECK(snapshot(*c.human) == original && c.start->isEnabled());
    c.start->click();
    CHECK(!c.start->isEnabled());
    checkHidden(*c.enemy);

    answerNewGame(QMessageBox::Yes);
    c.newGame->trigger();
    CHECK(c.human->visibleShipCount() == 0U);
    checkWaterAndShips(*c.human, 0);
    checkHidden(*c.enemy);
    CHECK(c.ship->currentIndex() == 0 && c.ship->isEnabled());
    CHECK(c.automatic->isEnabled() && !c.start->isEnabled());
    CHECK(c.orientation->text().contains(QStringLiteral("Horizontal")));
}

} // namespace

/**
 * @brief Run production deployment widgets with Qt offscreen events.
 * @param argc Command-line argument count.
 * @param argv Optional --snapshot PATH requests an image.
 * @return Success iff all checks pass.
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    const QStringList args = app.arguments();
    if (args.size() == 3 && args.at(1) == QStringLiteral("--snapshot")) {
        screenshotPath = args.at(2);
    } else if (args.size() != 1) {
        std::cerr << "Usage: battleships_deployment_tests [--snapshot PATH]\n";
        return EXIT_FAILURE;
    }
    Runner runner;
    runner.runCase("stage07.preview_reposition", testPreviewAndReposition);
    runner.runCase("stage07.manual_confirmation", testManualConfirmation);
    runner.runCase("stage07.automatic_reset", testAutomaticAndReset);
    const auto result = runner.summary();
    std::cout << "Deployment GUI summary: " << result.cases << " cases, "
              << result.failedCases << " failed cases, " << result.checks << " checks, "
              << result.failures << " failures\n";
    return result.failures == 0 && result.failedCases == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
