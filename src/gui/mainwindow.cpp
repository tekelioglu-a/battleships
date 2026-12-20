#include "mainwindow.h"
#include "boardwidget.h"
#include "coordinate.h"
#include "types.h"

#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QFont>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QString>
#include <QVBoxLayout>

using namespace battleships;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), rng_(QRandomGenerator::global()->generate())
{
    setWindowTitle(tr("Naval Battle"));
    setMinimumSize(740, 540);
    resize(1100, 740);

    createBoards();
    createMenus();
    refreshDeployment();
    statusBar()->showMessage(tr("Select a ship, hover over your board, and click to place it."));
}

/*
 * Preserve the Stage 6 board layout, but replace the temporary demonstration
 * with a live game and persistent deployment controls. The central parent
 * owns all layout children and both BoardWidget instances.
 */
void MainWindow::createBoards()
{
    auto *central = new QWidget(this);
    auto *page = new QVBoxLayout(central);
    page->setContentsMargins(18, 12, 18, 12);
    page->setSpacing(8);

    phaseLabel_ = new QLabel(central);
    phaseLabel_->setObjectName(QStringLiteral("phaseLabel"));
    phaseLabel_->setAlignment(Qt::AlignCenter);
    phaseLabel_->setWordWrap(true);
    page->addWidget(phaseLabel_);

    auto *boards = new QHBoxLayout;
    boards->setSpacing(24);
    page->addLayout(boards, 1);

    humanBoard_ = new BoardWidget(central);
    enemyBoard_ = new BoardWidget(central);
    humanBoard_->setObjectName(QStringLiteral("humanBoard"));
    enemyBoard_->setObjectName(QStringLiteral("enemyBoard"));
    humanBoard_->setAccessibleName(tr("Your fleet"));
    enemyBoard_->setAccessibleName(tr("Enemy waters"));

    // Use the same layout construction for each board and equal stretch.
    const auto addBoard = [central, boards](BoardWidget *board, const QString &title) {
        auto *column = new QVBoxLayout;
        auto *heading = new QLabel(title, central);
        QFont headingFont = heading->font();
        headingFont.setBold(true);
        if (headingFont.pointSize() > 0) {
            headingFont.setPointSize(headingFont.pointSize() + 3);
        }
        heading->setFont(headingFont);
        heading->setAlignment(Qt::AlignCenter);
        column->addWidget(heading);
        column->addWidget(board, 1);
        boards->addLayout(column, 1);
    };
    addBoard(humanBoard_, tr("Your fleet"));
    addBoard(enemyBoard_, tr("Enemy waters"));

    page->addWidget(createDeploymentControls(central));
    auto *legend = new QLabel(
        tr("+ Valid preview   |   ! Invalid preview   |   Steel hull: ship   |   ○ Miss   |   × Hit   |   Dark hull + × Sunk"),
        central);
    legend->setAlignment(Qt::AlignCenter);
    legend->setWordWrap(true);
    page->addWidget(legend);

    // Only the owner board's coordinate events can initiate placement. Enemy
    // clicks remain read-only even after confirmation; firing is Stage 8.
    connect(humanBoard_, &BoardWidget::cellHovered, this, &MainWindow::hoverOwnBoard);
    connect(humanBoard_, &BoardWidget::cellClicked, this, &MainWindow::placeSelected);
    connect(enemyBoard_, &BoardWidget::cellHovered, this,
        [this](int row, int column) { describeCell(*enemyBoard_, row, column); });
    connect(enemyBoard_, &BoardWidget::cellClicked, this,
        [this](int row, int column) { describeCell(*enemyBoard_, row, column); });
    setCentralWidget(central);
}

QWidget *MainWindow::createDeploymentControls(QWidget *parent)
{
    auto *panel = new QGroupBox(tr("Fleet deployment"), parent);
    auto *layout = new QVBoxLayout(panel);
    auto *selection = new QHBoxLayout;
    auto *shipLabel = new QLabel(tr("&Ship:"), panel);
    shipSelector_ = new QComboBox(panel);
    shipSelector_->setObjectName(QStringLiteral("shipSelector"));
    shipSelector_->setAccessibleName(tr("Ship selection"));
    shipLabel->setBuddy(shipSelector_);
    // One item per canonical identity; cruiser/submarine stay distinct.
    for (const auto &definition : kFleetDefinitions) {
        shipSelector_->addItem(shipName(definition.type));
    }
    orientationLabel_ = new QLabel(panel);
    orientationLabel_->setObjectName(QStringLiteral("orientationLabel"));
    rotateButton_ = new QPushButton(tr("Rotate (R)"), panel);
    rotateButton_->setObjectName(QStringLiteral("rotateButton"));
    removeButton_ = new QPushButton(tr("Remove ship"), panel);
    removeButton_->setObjectName(QStringLiteral("removeButton"));
    selection->addWidget(shipLabel);
    selection->addWidget(shipSelector_, 1);
    selection->addWidget(orientationLabel_);
    selection->addWidget(rotateButton_);
    selection->addWidget(removeButton_);
    layout->addLayout(selection);

    auto *actions = new QHBoxLayout;
    autoButton_ = new QPushButton(tr("Auto-place fleet"), panel);
    autoButton_->setObjectName(QStringLiteral("autoPlaceButton"));
    autoButton_->setToolTip(tr("Replace all current placements with a random legal fleet"));
    clearButton_ = new QPushButton(tr("Clear fleet"), panel);
    clearButton_->setObjectName(QStringLiteral("clearFleetButton"));
    startButton_ = new QPushButton(tr("Start Battle"), panel);
    startButton_->setObjectName(QStringLiteral("startBattleButton"));
    startButton_->setToolTip(tr("Confirm your completed fleet and prepare the battle"));
    actions->addWidget(autoButton_);
    actions->addWidget(clearButton_);
    actions->addStretch(1);
    actions->addWidget(startButton_);
    layout->addLayout(actions);

    connect(shipSelector_, &QComboBox::currentIndexChanged, this, &MainWindow::selectionChanged);
    connect(rotateButton_, &QPushButton::clicked, this, &MainWindow::rotateSelected);
    connect(removeButton_, &QPushButton::clicked, this, &MainWindow::removeSelected);
    connect(autoButton_, &QPushButton::clicked, this, &MainWindow::autoPlace);
    connect(clearButton_, &QPushButton::clicked, this, &MainWindow::clearPlacement);
    connect(startButton_, &QPushButton::clicked, this, &MainWindow::confirmFleet);
    // A window shortcut supports rotating while the pointer remains over the grid.
    auto *rotateShortcut = new QShortcut(QKeySequence(Qt::Key_R), this);
    connect(rotateShortcut, &QShortcut::activated, rotateButton_, &QPushButton::click);
    return panel;
}

std::optional<ShipType> MainWindow::selectedShip() const
{
    const int index = shipSelector_->currentIndex();
    if (index < 0 || static_cast<std::size_t>(index) >= kFleetDefinitions.size()) {
        return std::nullopt;
    }
    return kFleetDefinitions[static_cast<std::size_t>(index)].type;
}

QString MainWindow::shipName(ShipType type) const
{
    // Keep visible text translatable; lengths come separately from the core.
    switch (type) {
    case ShipType::AircraftCarrier: return tr("Aircraft carrier");
    case ShipType::Battleship: return tr("Battleship");
    case ShipType::Cruiser: return tr("Cruiser");
    case ShipType::Submarine: return tr("Submarine");
    case ShipType::Destroyer: return tr("Destroyer");
    }
    return tr("Unknown ship");
}

QString MainWindow::placementMessage(PlacementResult result) const
{
    switch (result) {
    case PlacementResult::Success: return tr("Valid placement");
    case PlacementResult::InvalidShipType: return tr("Invalid ship type");
    case PlacementResult::InvalidOrientation: return tr("Invalid direction");
    case PlacementResult::AlreadyPlaced: return tr("Ship already placed");
    case PlacementResult::OutOfBounds: return tr("Ship extends outside the board");
    case PlacementResult::Overlap: return tr("Ship overlaps another ship");
    case PlacementResult::InvalidPlayer: return tr("Invalid fleet owner");
    case PlacementResult::DeploymentClosed: return tr("Fleet is confirmed; placement is closed");
    }
    return tr("Invalid placement");
}

/*
 * Derive every visible state from the real GameEngine and its phase rather
 * than maintaining parallel placed flags or counting clicks in the GUI.
 */
void MainWindow::refreshDeployment()
{
    const auto *own = game_.boardForOwner(PlayerSide::Human);
    const auto target = game_.targetingView(PlayerSide::Human);
    if (own && target) {
        humanBoard_->setOwnerBoard(*own);
        enemyBoard_->setTargetingView(*target);
    }
    const bool editing = game_.phase() == GamePhase::Deployment;
    {
        // Rewriting the labels must not invoke selectionChanged recursively.
        const QSignalBlocker blocker(shipSelector_);
        for (std::size_t i = 0; i < kFleetDefinitions.size(); ++i) {
            const auto &definition = kFleetDefinitions[i];
            const bool placed = own && own->shipOfType(definition.type);
            shipSelector_->setItemText(static_cast<int>(i),
                tr("%1 (%2) — %3").arg(shipName(definition.type))
                .arg(definition.length).arg(placed ? tr("Placed") : tr("Not placed")));
        }
    }
    orientationLabel_->setText(orientation_ == Orientation::Horizontal
        ? tr("Horizontal →") : tr("Vertical ↓"));
    shipSelector_->setEnabled(editing);
    rotateButton_->setEnabled(editing && selectedShip().has_value());
    const auto selected = selectedShip();
    removeButton_->setEnabled(editing && own && selected && own->shipOfType(*selected));
    clearButton_->setEnabled(editing && own && own->deployedShipCount() != 0U);
    autoButton_->setEnabled(editing);
    startButton_->setEnabled(editing && own && own->isFleetComplete());

    if (editing) {
        phaseLabel_->setText(tr("Deploy your fleet — %1 of %2 ships placed")
            .arg(static_cast<int>(own ? own->deployedShipCount() : 0U))
            .arg(static_cast<int>(kFleetShipCount)));
    } else {
        phaseLabel_->setText(tr("Fleet confirmed — battle ready. Interactive firing follows in Stage 8."));
    }
    refreshPreview();
}

void MainWindow::selectionChanged()
{
    const auto type = selectedShip();
    const auto *own = game_.boardForOwner(PlayerSide::Human);
    const auto *ship = type && own ? own->shipOfType(*type) : nullptr;
    // Existing ships inherit their original orientation; unplaced ones default
    // to horizontal. A proposed rotation remains a preview until a click.
    orientation_ = ship ? ship->orientation() : Orientation::Horizontal;
    refreshDeployment();
}

void MainWindow::selectNextUndeployed()
{
    const auto *own = game_.boardForOwner(PlayerSide::Human);
    if (!own || own->isFleetComplete()) {
        return;
    }
    const auto current = static_cast<std::size_t>(shipSelector_->currentIndex());
    for (std::size_t offset = 1; offset <= kFleetShipCount; ++offset) {
        const auto next = (current + offset) % kFleetShipCount;
        if (!own->shipOfType(kFleetDefinitions[next].type)) {
            shipSelector_->setCurrentIndex(static_cast<int>(next));
            return;
        }
    }
}

void MainWindow::rotateSelected()
{
    if (game_.phase() != GamePhase::Deployment || !selectedShip()) {
        return;
    }
    orientation_ = orientation_ == Orientation::Horizontal
        ? Orientation::Vertical : Orientation::Horizontal;
    refreshDeployment();
    if (!hovered_.isValid()) {
        statusBar()->showMessage(tr("Direction changed; hover over your board to preview."));
    }
}

void MainWindow::refreshPreview()
{
    const auto type = selectedShip();
    if (game_.phase() != GamePhase::Deployment || !type || !hovered_.isValid()) {
        humanBoard_->clearPlacementPreview();
        return;
    }
    const auto result = game_.canSetShipPlacement(PlayerSide::Human, *type, hovered_, orientation_);
    humanBoard_->setPlacementPreview(*type, hovered_, orientation_, result);
    statusBar()->showMessage(tr("%1 — %2: %3")
        .arg(shipName(*type), BoardWidget::coordinateLabel(hovered_), placementMessage(result)));
}

void MainWindow::hoverOwnBoard(int row, int column)
{
    if (game_.phase() != GamePhase::Deployment) {
        describeCell(*humanBoard_, row, column);
        return;
    }
    hovered_ = {row, column};
    refreshPreview();
    if (!hovered_.isValid()) {
        statusBar()->showMessage(tr("Select a ship, hover over your board, and click to place it."));
    }
}

void MainWindow::placeSelected(int row, int column)
{
    if (game_.phase() != GamePhase::Deployment) {
        describeCell(*humanBoard_, row, column);
        return;
    }
    const auto type = selectedShip();
    const Coordinate origin{row, column};
    if (!type || !origin.isValid()) {
        return;
    }
    const auto *own = game_.boardForOwner(PlayerSide::Human);
    const bool wasPlaced = own && own->shipOfType(*type);

    // Validate again at commit time rather than trusting a cached preview.
    const auto result = game_.setShipPlacement(PlayerSide::Human, *type, origin, orientation_);
    if (result != PlacementResult::Success) {
        statusBar()->showMessage(tr("%1 — %2").arg(shipName(*type), placementMessage(result)));
        refreshPreview();
        return;
    }
    if (!wasPlaced) {
        selectNextUndeployed();
    }
    refreshDeployment();
    statusBar()->showMessage(tr("%1 %2 at %3.")
        .arg(shipName(*type), wasPlaced ? tr("moved") : tr("placed"),
             BoardWidget::coordinateLabel(origin)));
}

void MainWindow::removeSelected()
{
    const auto type = selectedShip();
    if (type && game_.removeShip(PlayerSide::Human, *type)) {
        refreshDeployment();
        statusBar()->showMessage(tr("%1 returned to the undeployed fleet.").arg(shipName(*type)));
    }
}

void MainWindow::autoPlace()
{
    if (game_.phase() != GamePhase::Deployment) {
        return;
    }
    if (game_.autoDeployFleet(PlayerSide::Human, rng_)) {
        resetSelection();
        selectionChanged(); // Derive the new selected ship's actual orientation.
        statusBar()->showMessage(tr("Complete fleet placed automatically. Review or start battle."));
    } else {
        statusBar()->showMessage(tr("Automatic placement failed; previous fleet retained."));
    }
}

void MainWindow::clearPlacement()
{
    if (game_.clearFleet(PlayerSide::Human)) {
        resetSelection();
        refreshDeployment();
        statusBar()->showMessage(tr("Fleet cleared. Select a ship to place."));
    }
}

void MainWindow::confirmFleet()
{
    const auto *own = game_.boardForOwner(PlayerSide::Human);
    if (game_.phase() != GamePhase::Deployment || !own || !own->isFleetComplete()) {
        return; // Even a directly invoked slot must respect the start gate.
    }
    // Deploy computer only after explicit human confirmation. The same
    // generator and engine validation apply to both sides, and no full enemy
    // board is ever passed to the presentation layer.
    if (!game_.autoDeployFleet(PlayerSide::Computer, rng_)
        || game_.startBattle() != StartResult::Started) {
        statusBar()->showMessage(tr("Battle could not be prepared. Review your fleet."));
        return;
    }
    hovered_ = {};
    humanBoard_->clearInteraction();
    enemyBoard_->clearInteraction();
    refreshDeployment();
    statusBar()->showMessage(tr("Fleet confirmed. The human has the first turn; firing is added in Stage 8."));
}

void MainWindow::resetSelection()
{
    const QSignalBlocker blocker(shipSelector_);
    shipSelector_->setCurrentIndex(0);
    orientation_ = Orientation::Horizontal;
    hovered_ = {};
    humanBoard_->clearInteraction();
    enemyBoard_->clearInteraction();
}

void MainWindow::requestNewGame()
{
    const auto *own = game_.boardForOwner(PlayerSide::Human);
    if ((own && own->deployedShipCount() != 0U) || game_.phase() != GamePhase::Deployment) {
        // New Game is destructive: ask before replacing a partial/confirmed fleet.
        const auto choice = QMessageBox::question(this, tr("New Game"),
            tr("Discard the current fleet and begin a new game?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (choice != QMessageBox::Yes) {
            return;
        }
    }
    game_.reset();
    resetSelection();
    refreshDeployment();
    statusBar()->showMessage(tr("New game. Select a ship to place."));
}

void MainWindow::describeCell(const BoardWidget &board, int row, int column)
{
    const Coordinate coordinate{row, column};
    if (!coordinate.isValid()) {
        statusBar()->showMessage(game_.phase() == GamePhase::Deployment
            ? tr("Deploy your fleet on the left board.")
            : tr("Fleet confirmed. Interactive firing follows in Stage 8."));
        return;
    }
    statusBar()->showMessage(tr("%1 — %2: %3")
        .arg(board.accessibleName(), BoardWidget::coordinateLabel(coordinate),
             board.cellDescription(coordinate)));
}

void MainWindow::createMenus()
{
    auto *gameMenu = menuBar()->addMenu(tr("&Game"));
    gameMenu->setObjectName(QStringLiteral("gameMenu"));

    auto *newGameAction = gameMenu->addAction(tr("&New Game"));
    newGameAction->setObjectName(QStringLiteral("newGameAction"));
    newGameAction->setShortcut(QKeySequence(QKeySequence::New));
    newGameAction->setStatusTip(tr("Start a new fleet deployment"));
    connect(newGameAction, &QAction::triggered, this, &MainWindow::requestNewGame);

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
           "Deploy your fleet manually or automatically, then select Start Battle.\nInteractive firing will be added in Stage 8.")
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
           "Stage 7 — Fleet deployment\n\n"
           "A desktop naval strategy game developed in C++17 with Qt 6 Widgets.")
            .arg(QCoreApplication::applicationVersion()));
}
