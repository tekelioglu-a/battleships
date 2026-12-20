#include "mainwindow.h"
#include "boardwidget.h"
#include "heatmapdialog.h"
#include "coordinate.h"
#include "types.h"

#include <QAction>
#include <QActionGroup>
#include <QCloseEvent>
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
#include <QPlainTextEdit>
#include <QRandomGenerator>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QStackedWidget>
#include <QTimer>
#include <QString>
#include <QVBoxLayout>

#include <algorithm>

using namespace battleships;

MainWindow::MainWindow(QWidget *parent)
    : MainWindow(QRandomGenerator::global()->generate(),
                 QRandomGenerator::global()->generate(), 350, parent)
{
}

MainWindow::MainWindow(std::uint32_t placementSeed, std::uint32_t targetingSeed,
    int computerDelayMs, QWidget *parent)
    : QMainWindow(parent), rng_(placementSeed), targetingRng_(targetingSeed)
{
    // Use one persistent Qt-owned timer, not a new queued callback per click.
    // Tests may request zero delay; normal games allow time to see the shot.
    computerTimer_ = new QTimer(this);
    computerTimer_->setObjectName(QStringLiteral("computerTurnTimer"));
    computerTimer_->setSingleShot(true);
    computerTimer_->setInterval(std::max(0, computerDelayMs));
    connect(computerTimer_, &QTimer::timeout, this, &MainWindow::playComputerTurn);
    setWindowTitle(tr("Naval Battle"));
    setMinimumSize(740, 540);
    resize(1100, 740);

    createBoards();
    createMenus();
    refreshGame();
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

    // Keep deployment widgets alive for New Game, and display the shot log
    // instead of disabled deployment controls throughout combat.
    phasePanels_ = new QStackedWidget(central);
    deploymentPanel_ = createDeploymentControls(phasePanels_);
    battlePanel_ = createBattlePanel(phasePanels_);
    phasePanels_->addWidget(deploymentPanel_);
    phasePanels_->addWidget(battlePanel_);
    page->addWidget(phasePanels_);
    auto *legend = new QLabel(
        tr("+ Valid preview   |   ! Invalid preview   |   Steel hull: ship   |   ○ Miss   |   × Hit   |   Dark hull + × Sunk"),
        central);
    legend->setAlignment(Qt::AlignCenter);
    legend->setWordWrap(true);
    page->addWidget(legend);

    // Owner events place/inspect; opponent clicks request a human shot only
    // when the authoritative engine permits it.
    connect(humanBoard_, &BoardWidget::cellHovered, this, &MainWindow::hoverOwnBoard);
    connect(humanBoard_, &BoardWidget::cellClicked, this, &MainWindow::placeSelected);
    connect(enemyBoard_, &BoardWidget::cellHovered, this,
        [this](int row, int column) { describeCell(*enemyBoard_, row, column); });
    connect(enemyBoard_, &BoardWidget::cellClicked, this, &MainWindow::fireAtEnemy);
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
    startButton_->setToolTip(tr("Confirm your completed fleet and begin the battle"));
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

QWidget *MainWindow::createBattlePanel(QWidget *parent)
{
    auto *panel = new QGroupBox(tr("Battle log"), parent);
    auto *layout = new QVBoxLayout(panel);
    fleetCounts_ = new QLabel(panel);
    fleetCounts_->setObjectName(QStringLiteral("fleetCounts"));
    fleetCounts_->setAlignment(Qt::AlignCenter);
    layout->addWidget(fleetCounts_);

    battleLog_ = new QPlainTextEdit(panel);
    battleLog_->setObjectName(QStringLiteral("battleLog"));
    battleLog_->setAccessibleName(tr("Chronological battle log"));
    battleLog_->setReadOnly(true);
    battleLog_->setLineWrapMode(QPlainTextEdit::NoWrap);
    battleLog_->setMaximumBlockCount(static_cast<int>(GameEngine::kHistoryCapacity));
    // Keep both square boards large even at the documented minimum size.
    battleLog_->setFixedHeight(84);
    layout->addWidget(battleLog_);
    return panel;
}

QString MainWindow::turnStatus() const
{
    switch (game_.phase()) {
    case GamePhase::Deployment:
        return tr("Deploy your fleet on the left board.");
    case GamePhase::Battle:
        return game_.currentTurn() == PlayerSide::Human
            ? tr("Your turn — click an untargeted square on the enemy board.")
            : tr("Computer's turn — %1 opponent selecting a target.").arg(difficultyName(difficulty_));
    case GamePhase::Finished:
        return game_.winner() == PlayerSide::Human
            ? tr("Victory — you win! Both fleets revealed.")
            : tr("Defeat — computer wins. Both fleets revealed.");
    }
    return {};
}

QString MainWindow::shotMessage(const ShotReport &report) const
{
    switch (report.outcome) {
    case ShotOutcome::InvalidPlayer: return tr("Invalid player");
    case ShotOutcome::BattleNotActive: return tr("Battle is not active");
    case ShotOutcome::WrongTurn: return tr("Wait for your turn");
    case ShotOutcome::InvalidCoordinate: return tr("Target is outside the board");
    case ShotOutcome::FleetIncomplete: return tr("Fleet incomplete");
    case ShotOutcome::FleetDestroyed: return tr("Fleet already destroyed");
    case ShotOutcome::AlreadyTargeted: return tr("Square already targeted — choose another");
    case ShotOutcome::Miss: return tr("Miss");
    case ShotOutcome::Hit: return tr("Hit");
    case ShotOutcome::Sunk:
        if (report.sunkShip) {
            return tr("Sunk %1 (%2 squares)").arg(shipName(report.sunkShip->type()))
                .arg(report.sunkShip->length());
        }
        return tr("Sunk");
    }
    return tr("Shot rejected");
}

void MainWindow::appendLastShot()
{
    // The engine records only accepted shots. Format that same public record;
    // do not maintain another mutable shot history in the controller.
    const auto count = game_.shotCount();
    if (count == 0U) {
        return;
    }
    const auto record = game_.historyAt(count - 1U);
    if (!record) {
        return;
    }
    const auto actor = record->attacker == PlayerSide::Human ? tr("You") : tr("Computer");
    battleLog_->appendPlainText(tr("%1. %2 → %3: %4")
        .arg(static_cast<int>(count))
        .arg(actor, BoardWidget::coordinateLabel(record->target), shotMessage(record->report)));
}

bool MainWindow::submitShot(PlayerSide side, Coordinate target)
{
    // Revalidate every requested move through the real engine, including
    // duplicate/out-of-turn coordinates; rejected moves must not be logged.
    const auto report = game_.fire(side, target);
    if (!report.accepted()) {
        statusBar()->showMessage(shotMessage(report));
        return false;
    }
    appendLastShot();
    refreshGame();
    const auto actor = side == PlayerSide::Human ? tr("You") : tr("Computer");
    const auto summary = tr("%1 → %2: %3")
        .arg(actor, BoardWidget::coordinateLabel(target), shotMessage(report));
    if (game_.phase() == GamePhase::Finished) {
        computerTimer_->stop(); // No retaliation after a winning shot.
        humanBoard_->clearInteraction();
        enemyBoard_->clearInteraction();
        statusBar()->showMessage(tr("%1    %2").arg(summary, turnStatus()));
    } else {
        statusBar()->showMessage(summary);
    }
    return true;
}

void MainWindow::fireAtEnemy(int row, int column)
{
    if (resetting_ || closing_) {
        return;
    }
    if (game_.phase() != GamePhase::Battle) {
        describeCell(*enemyBoard_, row, column);
        return;
    }
    // Engine enforces that only the human's turn and an untargeted coordinate
    // may be accepted. A valid non-winning move transfers the turn to the selected AI.
    if (submitShot(PlayerSide::Human, {row, column})) {
        scheduleComputerTurn();
    }
}

void MainWindow::scheduleComputerTurn()
{
    if (!resetting_ && !closing_ && game_.phase() == GamePhase::Battle
        && game_.currentTurn() == PlayerSide::Computer && !computerTimer_->isActive()) {
        computerTimer_->start(); // Single-shot: one accepted move, never a loop.
    }
}

void MainWindow::playComputerTurn()
{
    // A stale event or a callback inside a reset/close dialog is harmless.
    if (resetting_ || closing_ || game_.phase() != GamePhase::Battle
        || game_.currentTurn() != PlayerSide::Computer) {
        return;
    }

    const auto view = game_.targetingView(PlayerSide::Computer);
    const auto target = view ? strategyFor(difficulty_).selectTarget(*view, targetingRng_) : std::nullopt;
    if (!target) {
        // This cannot occur in a legal unfinished game: all squares fired
        // would imply all ships sunk. Report rather than fabricate a shot.
        statusBar()->showMessage(tr("No legal computer target remains. Start a new game."));
        return;
    }
    // The identical GameEngine::fire path applies damage and alternates turns.
    // Do not retry rejected shots: a rejection would indicate an invariant error.
    if (!submitShot(PlayerSide::Computer, *target)) {
        statusBar()->showMessage(tr("Computer target was rejected. Start a new game."));
    } else if (difficulty_ == Difficulty::Hard) {
        // Capture the accepted decision using the detached pre-shot view,
        // not the updated board or a second random draw.
        heatmapDialog_->recordDecision(*view, *target);
    }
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
void MainWindow::refreshGame()
{
    const auto *own = game_.boardForOwner(PlayerSide::Human);
    const auto target = game_.targetingView(PlayerSide::Human);
    if (own && target) {
        humanBoard_->setOwnerBoard(*own);
        if (game_.finalReveal(PlayerSide::Computer)) {
            // The engine explicitly authorizes reveal only at Finished.
            // Copy full geometry now so surviving enemy hulls can be drawn.
            enemyBoard_->setOwnerBoard(*game_.boardForOwner(PlayerSide::Computer));
        } else {
            enemyBoard_->setTargetingView(*target);
        }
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
        phaseLabel_->setText(turnStatus());
    }
    // Keep the active level visible at every phase. It is immutable after
    // confirmation, including while a computer turn or modal reset is pending.
    phaseLabel_->setText(tr("%1   |   Difficulty: %2").arg(phaseLabel_->text(), difficultyName(difficulty_)));
    difficultyActions_->setEnabled(editing && !resetting_ && !closing_);
    phasePanels_->setCurrentWidget(editing ? deploymentPanel_ : battlePanel_);
    // Enemy remaining ships is a public count derived only from sunk reports.
    const auto sunk = target ? std::count_if(target->sunkShips.begin(), target->sunkShips.end(),
        [](const auto &ship) { return ship.has_value(); }) : 0;
    fleetCounts_->setText(tr("Your ships remaining: %1     |     Enemy ships remaining: %2")
        .arg(static_cast<int>(own ? own->remainingShipCount() : 0U))
        .arg(static_cast<int>(kFleetShipCount) - static_cast<int>(sunk)));
    enemyBoard_->setCursor(game_.currentTurn() == PlayerSide::Human
                           ? Qt::CrossCursor : Qt::ArrowCursor);
    refreshPreview();
    refreshHeatmap();
}

void MainWindow::selectionChanged()
{
    const auto type = selectedShip();
    const auto *own = game_.boardForOwner(PlayerSide::Human);
    const auto *ship = type && own ? own->shipOfType(*type) : nullptr;
    // Existing ships inherit their original orientation; unplaced ones default
    // to horizontal. A proposed rotation remains a preview until a click.
    orientation_ = ship ? ship->orientation() : Orientation::Horizontal;
    refreshGame();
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
    refreshGame();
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
    refreshGame();
    statusBar()->showMessage(tr("%1 %2 at %3.")
        .arg(shipName(*type), wasPlaced ? tr("moved") : tr("placed"),
             BoardWidget::coordinateLabel(origin)));
}

void MainWindow::removeSelected()
{
    const auto type = selectedShip();
    if (type && game_.removeShip(PlayerSide::Human, *type)) {
        refreshGame();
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
        refreshGame();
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
    // generator and engine validation apply to both sides. During active combat
    // the enemy presentation receives only the sanitized targeting view.
    if (!game_.autoDeployFleet(PlayerSide::Computer, rng_)
        || game_.startBattle() != StartResult::Started) {
        statusBar()->showMessage(tr("Battle could not be prepared. Review your fleet."));
        return;
    }
    hovered_ = {};
    humanBoard_->clearInteraction();
    enemyBoard_->clearInteraction();
    refreshGame();
    battleLog_->clear();
    statusBar()->showMessage(turnStatus());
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
    if (resetting_ || closing_) {
        return;
    }
    // A modal QMessageBox runs a nested event loop. Pause the one owned timer
    // before opening it so cancelling never permits an unexpected old shot.
    resetting_ = true;
    difficultyActions_->setEnabled(false);
    computerTimer_->stop();

    const auto *own = game_.boardForOwner(PlayerSide::Human);
    if (game_.phase() != GamePhase::Finished
        && ((own && own->deployedShipCount() != 0U) || game_.phase() != GamePhase::Deployment)) {
        const auto choice = QMessageBox::question(this, tr("New Game"),
            tr("Discard the current fleet and begin a new game?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (choice != QMessageBox::Yes) {
            resetting_ = false;
            difficultyActions_->setEnabled(game_.phase() == GamePhase::Deployment && !closing_);
            scheduleComputerTurn(); // Resume exactly one pending turn if appropriate.
            return;
        }
    }
    if (closing_) {
        resetting_ = false;
        return;
    }
    game_.reset();
    heatmapDialog_->clearObservations();
    battleLog_->clear();
    resetSelection();
    resetting_ = false;
    refreshGame();
    statusBar()->showMessage(tr("New game. Select a ship to place."));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Both shutdown and New Game must invalidate pending computer actions.
    closing_ = true;
    heatmapDialog_->clearObservations();
    computerTimer_->stop();
    QMainWindow::closeEvent(event);
}

void MainWindow::describeCell(const BoardWidget &board, int row, int column)
{
    const Coordinate coordinate{row, column};
    if (!coordinate.isValid()) {
        statusBar()->showMessage(turnStatus());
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

    auto *settingsMenu = menuBar()->addMenu(tr("&Settings"));
    settingsMenu->setObjectName(QStringLiteral("settingsMenu"));
    auto *difficultyMenu = settingsMenu->addMenu(tr("&Difficulty"));
    difficultyMenu->setObjectName(QStringLiteral("difficultyMenu"));
    difficultyActions_ = new QActionGroup(this);
    difficultyActions_->setExclusive(true);
    // Stable IDs keep GUI tests independent of translated captions.
    const auto addDifficulty = [this, difficultyMenu](Difficulty level, const char *name) {
        auto *action = difficultyMenu->addAction(difficultyName(level));
        action->setObjectName(QString::fromLatin1(name));
        action->setCheckable(true);
        difficultyActions_->addAction(action);
        action->setChecked(level == difficulty_);
        connect(action, &QAction::triggered, this, [this, level]() { selectDifficulty(level); });
    };
    addDifficulty(Difficulty::Easy, "easyDifficultyAction");
    addDifficulty(Difficulty::Medium, "mediumDifficultyAction");
    addDifficulty(Difficulty::Hard, "hardDifficultyAction");

    settingsMenu->addSeparator();
    heatmapAction_ = settingsMenu->addAction(tr("Computer targeting &heatmap…"));
    heatmapAction_->setObjectName(QStringLiteral("heatmapAction"));
    heatmapDialog_ = new HeatmapDialog(this);
    connect(heatmapAction_, &QAction::triggered, this, &MainWindow::showHeatmap);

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
 * Availability follows the actual game phase and policy. The computer's
 * public targeting snapshot is the only input to the analysis dialog.
 * Retain the last observation at game over for post-game study.
 */
void MainWindow::refreshHeatmap()
{
    const bool available = difficulty_ == Difficulty::Hard
        && game_.phase() != GamePhase::Deployment && !closing_;
    heatmapAction_->setEnabled(available);
    if (available) {
        if (const auto view = game_.targetingView(PlayerSide::Computer)) {
            heatmapDialog_->setObservations(*view);
        }
    }
}

void MainWindow::showHeatmap()
{
    if (!heatmapAction_->isEnabled() || resetting_ || closing_) {
        return;
    }
    refreshHeatmap();
    heatmapDialog_->show(); // Modeless: the original battle can continue.
    heatmapDialog_->raise();
    heatmapDialog_->activateWindow();
}

/*
 * Difficulty remains a deployment choice. New Game retains the selected
 * policy and re-enables its actions; changing it never edits fleet geometry.
 */
void MainWindow::selectDifficulty(Difficulty difficulty)
{
    if (game_.phase() != GamePhase::Deployment || resetting_ || closing_) {
        return;
    }
    difficulty_ = difficulty;
    refreshGame();
}

QString MainWindow::difficultyName(Difficulty difficulty) const
{
    switch (difficulty) {
    case Difficulty::Easy: return tr("Easy");
    case Difficulty::Medium: return tr("Medium");
    case Difficulty::Hard: return tr("Hard");
    }
    return tr("Unknown");
}

/*
 * Preserve the original Help dialogue and obtain the board dimensions, ship
 * count and lengths from the new shared domain constants. The remainder of
 * the rules explains the selectable computer strategies.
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
           "Deploy your fleet manually or automatically, then select Start Battle.\nClick an untargeted enemy square on your turn. Choose Settings > Difficulty before starting battle. Easy fires randomly, Medium hunts and follows hits, and Hard scores possible remaining ship placements.")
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
           "Stage 10 — Placement-count targeting heatmap\n\n"
           "A desktop naval strategy game developed in C++17 with Qt 6 Widgets.")
            .arg(QCoreApplication::applicationVersion()));
}
