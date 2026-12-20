#include "mainwindow.h"
#include "boardwidget.h"
#include "gameengine.h"
#include "coordinate.h"
#include "types.h"

#include <QAction>
#include <QCoreApplication>
#include <QFont>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QString>
#include <QVBoxLayout>

#include <array>

namespace {

using namespace battleships;

// These fixed legal arrangements and shots are for visual demonstration only.
// They are not a deployment generator, a playable game or a computer strategy.
struct SamplePlacement
{
    ShipType type;
    Coordinate origin;
    Orientation direction;
};

constexpr std::array<SamplePlacement, kFleetShipCount> humanFleet{{
    {ShipType::AircraftCarrier, {1, 1}, Orientation::Horizontal},
    {ShipType::Battleship, {3, 7}, Orientation::Vertical},
    {ShipType::Cruiser, {5, 1}, Orientation::Horizontal},
    {ShipType::Submarine, {0, 9}, Orientation::Vertical},
    {ShipType::Destroyer, {8, 4}, Orientation::Horizontal}
}};

constexpr std::array<SamplePlacement, kFleetShipCount> enemyFleet{{
    {ShipType::AircraftCarrier, {2, 1}, Orientation::Horizontal},
    {ShipType::Battleship, {4, 6}, Orientation::Vertical},
    {ShipType::Cruiser, {0, 6}, Orientation::Horizontal},
    {ShipType::Submarine, {6, 1}, Orientation::Vertical},
    {ShipType::Destroyer, {8, 7}, Orientation::Horizontal}
}};

// Sink a destroyer on each side and observe two hits and two misses as well.
constexpr std::array<Coordinate, 6> humanShots{{
    {8, 7}, {8, 8}, {2, 2}, {4, 0}, {7, 4}, {6, 6}
}};
constexpr std::array<Coordinate, 6> enemyShots{{
    {8, 4}, {8, 5}, {1, 2}, {0, 0}, {7, 3}, {4, 7}
}};

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Naval Battle"));
    setMinimumSize(660, 420);
    resize(1000, 620);

    createBoards();
    createMenus();

    if (showBoardDemonstration()) {
        statusBar()->showMessage(tr("Board preview — click any square to inspect it."));
    } else {
        // An unexpected sample failure must never masquerade as a real battle.
        statusBar()->showMessage(tr("The board preview could not be generated."));
    }
}

/*
 * Build the common layout once. Qt parent ownership handles the widget and
 * layout lifetimes, and equal layout stretch keeps the two boards the same size.
 */
void MainWindow::createBoards()
{
    auto *central = new QWidget(this);
    auto *page = new QVBoxLayout(central);
    page->setContentsMargins(18, 12, 18, 12);
    page->setSpacing(8);

    auto *preview = new QLabel(
        tr("Board preview — sample positions and shots; no active game."), central);
    preview->setAlignment(Qt::AlignCenter);
    preview->setWordWrap(true);
    page->addWidget(preview);

    auto *boards = new QHBoxLayout;
    boards->setSpacing(24);
    page->addLayout(boards, 1);

    // Use the same BoardWidget class and configure it only through its public API.
    humanBoard_ = new BoardWidget(central);
    enemyBoard_ = new BoardWidget(central);
    humanBoard_->setObjectName(QStringLiteral("humanBoard"));
    enemyBoard_->setObjectName(QStringLiteral("enemyBoard"));
    humanBoard_->setAccessibleName(tr("Your fleet"));
    enemyBoard_->setAccessibleName(tr("Enemy waters"));

    // Each column is assembled by one helper; headings remain independent of
    // the painter so that the reusable BoardWidget can also be used elsewhere.
    const auto addBoard = [central, boards](BoardWidget *board, const QString &title) {
        auto *column = new QVBoxLayout;
        auto *heading = new QLabel(title, central);
        QFont headingFont = heading->font();
        headingFont.setBold(true);
        headingFont.setPointSize(headingFont.pointSize() + 3);
        heading->setFont(headingFont);
        heading->setAlignment(Qt::AlignCenter);
        column->addWidget(heading);
        column->addWidget(board, 1);
        boards->addLayout(column, 1);
    };
    addBoard(humanBoard_, tr("Your fleet"));
    addBoard(enemyBoard_, tr("Enemy waters"));

    // The legend describes the actual painter symbols, not colour alone.
    auto *legend = new QLabel(
        tr("Steel hull: ship   |   ○ Miss   |   × Hit   |   Dark hull + × Sunk"), central);
    legend->setAlignment(Qt::AlignCenter);
    legend->setWordWrap(true);
    page->addWidget(legend);

    for (auto *board : {humanBoard_, enemyBoard_}) {
        // A lambda is a Qt slot/receiver here. Explicitly bind the originating
        // widget so both boards can share identical status handling.
        connect(board, &BoardWidget::cellClicked, this,
            [this, board](int row, int column) { describeCell(*board, row, column, true); });
        connect(board, &BoardWidget::cellHovered, this,
            [this, board](int row, int column) { describeCell(*board, row, column, false); });
    }
    setCentralWidget(central);
}

/*
 * Exercise the actual placement, turn and combat engine rather than invent
 * display states. The local game is intentionally discarded after snapshotting.
 * Only the human full board and the human's sanitized opponent view are sent
 * to the widgets, so even the demo cannot disclose unhit enemy ships.
 */
bool MainWindow::showBoardDemonstration()
{
    GameEngine sample;
    for (const auto &placement : humanFleet) {
        if (sample.placeShip(PlayerSide::Human, placement.type, placement.origin,
                             placement.direction) != PlacementResult::Success) {
            return false;
        }
    }
    for (const auto &placement : enemyFleet) {
        if (sample.placeShip(PlayerSide::Computer, placement.type, placement.origin,
                             placement.direction) != PlacementResult::Success) {
            return false;
        }
    }
    if (sample.startBattle() != StartResult::Started) {
        return false;
    }
    for (std::size_t i = 0; i < humanShots.size(); ++i) {
        // Submit alternating legal shots through the same public engine API.
        if (!sample.fire(PlayerSide::Human, humanShots[i]).accepted()
            || !sample.fire(PlayerSide::Computer, enemyShots[i]).accepted()) {
            return false;
        }
    }
    const auto *own = sample.boardForOwner(PlayerSide::Human);
    const auto target = sample.targetingView(PlayerSide::Human);
    if (!own || !target) {
        return false;
    }
    humanBoard_->setOwnerBoard(*own);
    enemyBoard_->setTargetingView(*target);
    return true;
}

void MainWindow::describeCell(const BoardWidget &board, int row, int column, bool selected)
{
    const Coordinate coordinate{row, column};
    if (!coordinate.isValid()) {
        statusBar()->showMessage(tr("Board preview — click any square to inspect it."));
        return;
    }
    // A click only reports and highlights the square. Stage 7/8 will connect
    // valid interaction to deployment and shooting, not alter the painter.
    const auto name = board.accessibleName();
    const auto label = BoardWidget::coordinateLabel(coordinate);
    const auto state = board.cellDescription(coordinate);
    statusBar()->showMessage(selected ? tr("%1 — %2: %3 (selected)").arg(name, label, state)
                                     : tr("%1 — %2: %3").arg(name, label, state));
}

void MainWindow::createMenus()
{
    auto *gameMenu = menuBar()->addMenu(tr("&Game"));
    gameMenu->setObjectName(QStringLiteral("gameMenu"));

    auto *newGameAction = gameMenu->addAction(tr("&New Game"));
    newGameAction->setObjectName(QStringLiteral("newGameAction"));
    newGameAction->setShortcut(QKeySequence(QKeySequence::New));
    // Deliberately disabled until the interactive fleet setup UI is implemented.
    newGameAction->setEnabled(false);
    newGameAction->setStatusTip(tr("Available when game setup is implemented"));

    gameMenu->addSeparator();

    auto *exitAction = gameMenu->addAction(tr("E&xit"));
    exitAction->setObjectName(QStringLiteral("exitAction"));
    exitAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    auto *helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->setObjectName(QStringLiteral("helpMenu"));

    auto *rulesAction = helpMenu->addAction(tr("&Rules"));
    rulesAction->setObjectName(QStringLiteral("rulesAction"));
    connect(rulesAction, &QAction::triggered, this, &MainWindow::showRules);

    auto *aboutAction = helpMenu->addAction(tr("&About Naval Battle"));
    aboutAction->setObjectName(QStringLiteral("aboutAction"));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
}

/*
 * Preserve the original Help dialogue and obtain the board dimensions, ship
 * count and lengths from the new shared domain constants. The remainder of
 * the rules describes the headless combat engine; interactive gameplay follows later.
 */
void MainWindow::showRules()
{
    QMessageBox::information(
        this,
        tr("Game rules"),
        tr("Each player has a %1 × %2 board and a %3-ship fleet:\n"
           "Carrier (%4), battleship (%5), cruiser (%6), submarine (%7), "
           "and destroyer (%8).\n\n"
           "Ships are placed horizontally or vertically. They may touch, "
           "but must not overlap or extend beyond the board.\n\n"
           "The human player fires first. Players alternate after every "
           "valid shot, whether it hits or misses. Repeated shots are not allowed.\n\n"
           "The first player to sink all five opposing ships wins.\n\n"
           "Interactive gameplay will be added in subsequent development stages.")
            // Keep the existing translatable rules help, but derive numerical
            // values from the core instead of maintaining a second rule table.
            .arg(battleships::kBoardRows)
            .arg(battleships::kBoardColumns)
            .arg(static_cast<int>(battleships::kFleetShipCount))
            .arg(battleships::shipLength(battleships::ShipType::AircraftCarrier))
            .arg(battleships::shipLength(battleships::ShipType::Battleship))
            .arg(battleships::shipLength(battleships::ShipType::Cruiser))
            .arg(battleships::shipLength(battleships::ShipType::Submarine))
            .arg(battleships::shipLength(battleships::ShipType::Destroyer)));
}

void MainWindow::showAbout()
{
    QMessageBox::about(
        this,
        tr("About Naval Battle"),
        tr("Naval Battle %1\n"
           "Stage 6 — Graphical boards\n\n"
           "A desktop naval strategy game developed in C++17 with Qt 6 Widgets.")
            .arg(QCoreApplication::applicationVersion()));
}
