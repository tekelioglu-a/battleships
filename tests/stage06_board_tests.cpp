#include "boardwidget.h"
#include "mainwindow.h"
#include "test_fixtures.h"
#include "test_support.h"

#include <QApplication>
#include <QCoreApplication>
#include <QEvent>
#include <QImage>
#include <QMouseEvent>
#include <QStatusBar>
#include <QStringList>

#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {

using namespace battleships;
using namespace battleships::tests;
using DisplayCell = BoardWidget::DisplayCell;

/**
 * @brief Paint the actual widget into a deterministic image without a display.
 * @param board Widget to render, using its current size and state.
 * @return Image in an explicitly selected pixel format.
 */
QImage renderBoard(BoardWidget &board)
{
    QImage image(board.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    board.render(&image);
    return image;
}

/**
 * @brief Send a synthetic Qt mouse event directly through the widget event path.
 * @param board Destination widget.
 * @param type Mouse press or move event.
 * @param position Local logical pixel position.
 * @param button Button causing the event, or NoButton for hover.
 */
void sendMouse(BoardWidget &board, QEvent::Type type, const QPointF &position,
               Qt::MouseButton button = Qt::NoButton)
{
    const QPointF global = board.mapToGlobal(position);
    QMouseEvent event(type, position, global, button, button, Qt::NoModifier);
    QCoreApplication::sendEvent(&board, &event);
}

/**
 * @brief Exhaust every cell center over several aspect ratios and check edges.
 *
 * This also tests the exact half-open grid boundary, every internal cell
 * boundary, label gutters, invalid coordinates and finite-input checks.
 */
void testGeometry()
{
    BoardWidget board;
    CHECK(BoardWidget::coordinateLabel({0, 0}) == QStringLiteral("A1"));
    CHECK(BoardWidget::coordinateLabel({9, 9}) == QStringLiteral("J10"));
    CHECK(BoardWidget::coordinateLabel({-1, 0}).isEmpty());
    CHECK(BoardWidget::coordinateLabel({0, 10}).isEmpty());

    const std::array<QSize, 5> sizes{{{254, 254}, {430, 420}, {650, 330},
                                     {340, 650}, {803, 671}}};
    for (const auto size : sizes) {
        board.resize(size);
        const QRect grid = board.gridRect();
        REQUIRE(!grid.isEmpty());
        CHECK(grid.width() == grid.height());
        const int side = grid.width() / kBoardColumns;
        CHECK(grid.width() == side * kBoardColumns);
        CHECK(grid.x() >= side && grid.y() >= side);
        CHECK(grid.x() + grid.width() <= board.width());
        CHECK(grid.y() + grid.height() <= board.height());

        for (int row = 0; row < kBoardRows; ++row) {
            for (int column = 0; column < kBoardColumns; ++column) {
                const Coordinate expected{row, column};
                const QRect cell = board.cellRect(expected);
                CHECK(cell.width() == side && cell.height() == side);
                CHECK(grid.contains(cell));
                CHECK(board.coordinateAt(QRectF(cell).center()) == expected);
                // A point on a cell's top/left edge belongs to that cell.
                CHECK(board.coordinateAt(QPointF(cell.topLeft())) == expected);
                CHECK(BoardWidget::coordinateLabel(expected)
                      == QString(QChar(static_cast<ushort>('A' + row)))
                         + QString::number(column + 1));
            }
        }
        CHECK(!board.coordinateAt({grid.x() - 0.1, qreal(grid.y())}).isValid());
        CHECK(!board.coordinateAt({qreal(grid.x()), grid.y() - 0.1}).isValid());
        CHECK(!board.coordinateAt({qreal(grid.x() + grid.width()), qreal(grid.y())}).isValid());
        CHECK(!board.coordinateAt({qreal(grid.x()), qreal(grid.y() + grid.height())}).isValid());
        CHECK(!board.coordinateAt({-1, -1}).isValid());
        CHECK(!board.coordinateAt({std::numeric_limits<qreal>::quiet_NaN(), 0}).isValid());
        CHECK(!board.coordinateAt({std::numeric_limits<qreal>::infinity(), 0}).isValid());
        CHECK(board.cellRect({-1, 0}).isEmpty());
        CHECK(board.cellRect({0, 10}).isEmpty());
    }

    // Explicitly exercise defensive zero/tiny geometry outside normal layout.
    board.resize(1, 1);
    CHECK(board.gridRect().isEmpty());
    CHECK(!board.coordinateAt({0, 0}).isValid());
}

/**
 * @brief Test actual Qt mouse dispatch and emitted row/column signals.
 *
 * Duplicate hover moves are suppressed; hover exit is invalid (-1,-1).
 * Only left-button presses inside the playable grid produce click signals.
 */
void testMouseSignals()
{
    BoardWidget board;
    board.resize(420, 420);
    int clicks = 0;
    int hovers = 0;
    Coordinate clicked;
    Coordinate hovered;
    QObject::connect(&board, &BoardWidget::cellClicked, &board, [&](int row, int column) {
        ++clicks;
        clicked = {row, column};
    });
    QObject::connect(&board, &BoardWidget::cellHovered, &board, [&](int row, int column) {
        ++hovers;
        hovered = {row, column};
    });

    // Check every playable square's event path in the same reusable widget.
    for (int row = 0; row < kBoardRows; ++row) {
        for (int column = 0; column < kBoardColumns; ++column) {
            const Coordinate expected{row, column};
            const QPointF center = QRectF(board.cellRect(expected)).center();
            sendMouse(board, QEvent::MouseMove, center);
            CHECK(hovered == expected);
            sendMouse(board, QEvent::MouseButtonPress, center, Qt::LeftButton);
            CHECK(clicked == expected);
        }
    }
    CHECK(clicks == 100 && hovers == 100);
    const QPointF last = QRectF(board.cellRect({9, 9})).center();
    sendMouse(board, QEvent::MouseMove, last);
    CHECK(hovers == 100);
    sendMouse(board, QEvent::MouseButtonPress, last, Qt::RightButton);
    const QPointF gutter(board.gridRect().x() - 1, board.gridRect().y());
    sendMouse(board, QEvent::MouseButtonPress, gutter, Qt::LeftButton);
    sendMouse(board, QEvent::MouseButtonPress,
              {qreal(board.gridRect().x() + board.gridRect().width()), last.y()},
              Qt::LeftButton);
    CHECK(clicks == 100);
    sendMouse(board, QEvent::MouseMove, gutter);
    CHECK(hovers == 101 && !hovered.isValid());
    sendMouse(board, QEvent::MouseMove, last);
    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(&board, &leave);
    CHECK(hovers == 103 && !hovered.isValid());
    CHECK(board.displayedCell({9, 9}) == DisplayCell::Unknown); // No mutation from clicks.
}

/**
 * @brief Compare detached snapshots and actual rendered images for visibility.
 */
void testSnapshotsAndRendering()
{
    Board a;
    Board b;
    deploy(a, fleetA);
    deploy(b, fleetB);
    REQUIRE(a.isFleetComplete() && b.isFleetComplete());

    BoardWidget board;
    board.resize(420, 420);
    board.setOwnerBoard(a);
    CHECK(board.visibleShipCount() == 5);
    CHECK(board.displayedCell({0, 0}) == DisplayCell::Ship);
    CHECK(board.displayedCell({4, 4}) == DisplayCell::Water);
    CHECK(!board.displayedCell({10, 0}));
    const QImage ownBefore = renderBoard(board);
    REQUIRE(!ownBefore.isNull());

    // Even after an owner view, hidden enemy geometry must not be retained.
    board.setTargetingView(a.targetingView());
    CHECK(board.visibleShipCount() == 0);
    for (int row = 0; row < kBoardRows; ++row) {
        for (int column = 0; column < kBoardColumns; ++column) {
            CHECK(board.displayedCell({row, column}) == DisplayCell::Unknown);
        }
    }
    const QImage hiddenA = renderBoard(board);
    board.setTargetingView(b.targetingView());
    const QImage hiddenB = renderBoard(board);
    CHECK(hiddenA == hiddenB); // Different undiscovered fleets, identical images.

    // Apply real incoming shots, but the widget retains its previous value copy.
    CHECK(a.receiveShot({0, 0}).outcome == ShotOutcome::Hit);
    CHECK(a.receiveShot({4, 4}).outcome == ShotOutcome::Miss);
    CHECK(a.receiveShot({8, 9}).outcome == ShotOutcome::Hit);
    CHECK(a.receiveShot({9, 9}).outcome == ShotOutcome::Sunk);
    CHECK(board.displayedCell({0, 0}) == DisplayCell::Unknown);

    board.setOwnerBoard(a);
    CHECK(board.displayedCell({0, 0}) == DisplayCell::Hit);
    CHECK(board.displayedCell({4, 4}) == DisplayCell::Miss);
    CHECK(board.displayedCell({8, 9}) == DisplayCell::Sunk);
    CHECK(board.displayedCell({9, 9}) == DisplayCell::Sunk);
    const QImage ownAfter = renderBoard(board);
    CHECK(ownBefore.copy(board.cellRect({0, 0})) != ownAfter.copy(board.cellRect({0, 0})));
    CHECK(ownBefore.copy(board.cellRect({4, 4})) != ownAfter.copy(board.cellRect({4, 4})));
    CHECK(ownBefore.copy(board.cellRect({8, 9})) != ownAfter.copy(board.cellRect({8, 9})));

    board.setTargetingView(a.targetingView());
    CHECK(board.visibleShipCount() == 1);
    CHECK(board.displayedCell({0, 1}) == DisplayCell::Unknown); // Unhit carrier.
    CHECK(board.displayedCell({0, 0}) == DisplayCell::Hit);
    CHECK(board.displayedCell({4, 4}) == DisplayCell::Miss);
    CHECK(board.displayedCell({8, 9}) == DisplayCell::Sunk);
    CHECK(board.displayedCell({9, 9}) == DisplayCell::Sunk);
    const QImage targetAfter = renderBoard(board);
    CHECK(hiddenA.copy(board.cellRect({0, 1})) == targetAfter.copy(board.cellRect({0, 1})));
    CHECK(hiddenA.copy(board.cellRect({0, 0})) != targetAfter.copy(board.cellRect({0, 0})));
    CHECK(hiddenA.copy(board.cellRect({4, 4})) != targetAfter.copy(board.cellRect({4, 4})));
    CHECK(hiddenA.copy(board.cellRect({8, 9})) != targetAfter.copy(board.cellRect({8, 9})));

    // Real ship removal does not mutate either stored snapshot or image.
    a.clear();
    CHECK(board.displayedCell({8, 9}) == DisplayCell::Sunk);
    CHECK(board.visibleShipCount() == 1);
    board.setTargetingView(a.targetingView());
    CHECK(board.visibleShipCount() == 0);
    CHECK(renderBoard(board) == hiddenA);
}

/**
 * @brief Check the actual app window, its two distinct instances and status slot.
 * @param screenshot Optional path for a verified preview image (test utility).
 */
void testWindow(const QString &screenshot)
{
    MainWindow window;
    window.show();
    QApplication::processEvents();
    const auto allBoards = window.findChildren<BoardWidget *>();
    REQUIRE(allBoards.size() == 2);
    auto *human = window.findChild<BoardWidget *>(QStringLiteral("humanBoard"));
    auto *enemy = window.findChild<BoardWidget *>(QStringLiteral("enemyBoard"));
    REQUIRE(human && enemy && human != enemy);
    CHECK(human->mapTo(&window, QPoint(0, 0)).x() < enemy->mapTo(&window, QPoint(0, 0)).x());
    CHECK(human->gridRect().size() == enemy->gridRect().size());
    CHECK(human->visibleShipCount() == 5);
    CHECK(enemy->visibleShipCount() == 1);
    CHECK(human->displayedCell({1, 1}) == DisplayCell::Ship);
    CHECK(enemy->displayedCell({2, 1}) == DisplayCell::Unknown);
    CHECK(enemy->displayedCell({2, 2}) == DisplayCell::Hit);
    CHECK(enemy->displayedCell({4, 0}) == DisplayCell::Miss);
    CHECK(enemy->displayedCell({8, 7}) == DisplayCell::Sunk);

    // Verify the normal and minimum layout with equal, non-overlapping grids.
    for (const auto size : {QSize(1000, 620), QSize(660, 420), QSize(1240, 700)}) {
        window.resize(size);
        QApplication::processEvents();
        const QRect left(human->mapTo(&window, human->gridRect().topLeft()),
                         human->gridRect().size());
        const QRect right(enemy->mapTo(&window, enemy->gridRect().topLeft()),
                          enemy->gridRect().size());
        CHECK(!left.isEmpty() && !right.isEmpty());
        CHECK(left.width() == left.height() && left.size() == right.size());
        CHECK(left.right() < right.left());
        CHECK(window.rect().contains(left) && window.rect().contains(right));
    }
    window.resize(1000, 620);
    QApplication::processEvents();

    // Capture an unselected board before testing click feedback, if requested.
    if (!screenshot.isEmpty()) {
        CHECK(window.grab().save(screenshot));
    }
    sendMouse(*enemy, QEvent::MouseButtonPress,
              QRectF(enemy->cellRect({2, 2})).center(), Qt::LeftButton);
    CHECK(window.statusBar()->currentMessage().contains(QStringLiteral("C3")));
    CHECK(window.statusBar()->currentMessage().contains(enemy->cellDescription({2, 2})));
    CHECK(enemy->displayedCell({2, 2}) == DisplayCell::Hit);
    sendMouse(*human, QEvent::MouseButtonPress,
              QRectF(human->cellRect({1, 1})).center(), Qt::LeftButton);
    CHECK(window.statusBar()->currentMessage().contains(QStringLiteral("B2")));
    CHECK(human->displayedCell({1, 1}) == DisplayCell::Ship);
    window.close();
}

// Shared runner uses function-pointer cases; keep the optional screenshot path
// in test-only state rather than changing the application or production widget.
QString screenshotPath;

/**
 * @brief Register the actual application-window test with the optional snapshot.
 */
void testApplicationWindow()
{
    testWindow(screenshotPath);
}

} // namespace

/**
 * @brief Run graphical regression tests in the real Qt event environment.
 * @param argc Command-line argument count.
 * @param argv Command-line arguments; optional --snapshot PATH for inspection.
 * @return Exit success only when all graphical checks pass.
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    const QStringList args = app.arguments();
    if (args.size() == 3 && args.at(1) == QStringLiteral("--snapshot")) {
        screenshotPath = args.at(2);
    } else if (args.size() != 1) {
        std::cerr << "Usage: battleships_board_tests [--snapshot PATH]\n";
        return EXIT_FAILURE;
    }

    Runner runner;
    runner.runCase("stage06.geometry", testGeometry);
    runner.runCase("stage06.mouse_signals", testMouseSignals);
    runner.runCase("stage06.snapshots_rendering", testSnapshotsAndRendering);
    runner.runCase("stage06.application_window", testApplicationWindow);
    const Summary result = runner.summary();
    std::cout << "Graphical regression summary: " << result.cases << " cases, "
              << result.failedCases << " failed cases, " << result.checks
              << " checks, " << result.failures << " failures\n";
    return result.failures == 0 && result.failedCases == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
