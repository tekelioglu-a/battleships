#include "mainwindow.h"
#include "audiovisualdialog.h"
#include "fleetstrip.h"
#include "soundmanager.h"
#include "visualassets.h"
#include "windowfit.h"
#include "historydialog.h"
#include "history.h"
#include "preferences.h"
#include <QFileDialog>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include "localization.h"
#include "boardwidget.h"
#include "heatmapdialog.h"
#include "coordinate.h"
#include "types.h"

#include <QAbstractButton>
#include <QAction>
#include <QActionGroup>
#include <QCloseEvent>
#include <QComboBox>
#include <QCoreApplication>
#include <QFont>
#include <QIcon>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QRandomGenerator>
#include <QResizeEvent>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QStackedWidget>
#include <QTimer>
#include <QString>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>

using namespace battleships;

namespace {

// The hidden page in a normal QStackedWidget contributes its minimum size.
// That is unnecessary here: placement controls and the battle log never
// coexist on screen. Use the visible page's actual layout hints so fonts and
// control metrics on different systems cannot reserve invisible space.
class PhasePanelStack final : public QStackedWidget
{
public:
    explicit PhasePanelStack(QWidget *parent) : QStackedWidget(parent)
    {
        connect(this, &QStackedWidget::currentChanged, this, [this] {
            updateGeometry();
        });
    }
    QSize sizeHint() const override
    {
        return currentWidget() ? currentWidget()->sizeHint() : QSize();
    }
    QSize minimumSizeHint() const override
    {
        return currentWidget() ? currentWidget()->minimumSizeHint() : QSize();
    }
};

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : MainWindow(QRandomGenerator::global()->generate(),
                 QRandomGenerator::global()->generate(), 350, parent, true)
{
}

MainWindow::MainWindow(std::uint32_t placementSeed, std::uint32_t targetingSeed,
    int computerDelayMs, QWidget *parent, bool persistPreferencesAndHistory)
    : QMainWindow(parent), rng_(placementSeed), targetingRng_(targetingSeed),
      difficulty_(persistPreferencesAndHistory ? preferences::loadDifficulty() : kDefaultDifficulty),
      sessionId_(persistence::newSessionId()), persistent_(persistPreferencesAndHistory),
      av_(persistent_ ? preferences::loadAudioVisual() : preferences::AudioVisual{false,70,false,true})
{
    // Use one persistent Qt-owned timer, not a new queued callback per click.
    // Tests may request zero delay; normal games allow time to see the shot.
    computerTimer_ = new QTimer(this);
    computerTimer_->setObjectName(QStringLiteral("computerTurnTimer"));
    computerTimer_->setSingleShot(true);
    computerTimer_->setInterval(std::max(0, computerDelayMs));
    connect(computerTimer_, &QTimer::timeout, this, &MainWindow::playComputerTurn);

    sound_ = new visual::SoundManager(this);
    createBoards();
    createMenus();
    applyAudioVisual();
    retranslateUi();
    // The initial desktop window grows on spacious monitors but leaves room
    // for the operating-system title bar, borders and taskbar on VGA.
    visual::fitToAvailableScreen(*this, QSize(1100, 820));
    statusBar()->showMessage(i18n::text("deployment.instructions"));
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
    page->setContentsMargins(5, 2, 5, 2);
    page->setSpacing(2);

    phaseLabel_ = new QLabel(central);
    phaseLabel_->setObjectName(QStringLiteral("phaseLabel"));
    phaseLabel_->setAlignment(Qt::AlignCenter);
    phaseLabel_->setWordWrap(true);
    phaseLabel_->setStyleSheet(QStringLiteral("QLabel { background: #173b4b; color: #f1f7f9; padding: 1px; border-radius: 4px; font-weight: bold; }"));
    page->addWidget(phaseLabel_);

    auto *boards = new QHBoxLayout;
    boards->setSpacing(8);
    page->addLayout(boards, 1);

    humanBoard_ = new BoardWidget(central);
    enemyBoard_ = new BoardWidget(central);
    humanBoard_->setObjectName(QStringLiteral("humanBoard"));
    enemyBoard_->setObjectName(QStringLiteral("enemyBoard"));

    humanFleet_ = new visual::FleetStrip(central);
    enemyFleet_ = new visual::FleetStrip(central);
    humanFleet_->setObjectName(QStringLiteral("humanFleetStrip"));
    enemyFleet_->setObjectName(QStringLiteral("enemyFleetStrip"));

    // Use the same layout construction for each board and equal stretch.
    const auto addBoard = [central, boards](BoardWidget *board, visual::FleetStrip *fleet) {
        auto *column = new QVBoxLayout;
        column->setSpacing(2);
        auto *header = new QHBoxLayout;
        header->setSpacing(4);
        auto *heading = new QLabel(central);
        heading->setObjectName(board->objectName() + QStringLiteral("Heading"));
        QFont headingFont = heading->font();
        headingFont.setBold(true);
        if (headingFont.pointSize() > 0) {
            headingFont.setPointSize(headingFont.pointSize() + 1);
        }
        heading->setFont(headingFont);
        heading->setAlignment(Qt::AlignCenter);
        // Put the board name and the five portraits in a single row.
        // This preserves the public fleet display while reclaiming one
        // entire row for the square grid on a short screen.
        header->addWidget(heading);
        header->addWidget(fleet, 1);
        column->addLayout(header);
        column->addWidget(board, 1);
        boards->addLayout(column, 1);
    };
    addBoard(humanBoard_, humanFleet_);
    addBoard(enemyBoard_, enemyFleet_);

    // Keep deployment widgets alive for New Game, and display the shot log
    // instead of disabled deployment controls throughout combat.
    phasePanels_ = new PhasePanelStack(central);
    phasePanels_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    deploymentPanel_ = createDeploymentControls(phasePanels_);
    battlePanel_ = createBattlePanel(phasePanels_);
    phasePanels_->addWidget(deploymentPanel_);
    phasePanels_->addWidget(battlePanel_);
    page->addWidget(phasePanels_);
    auto *legend = new QLabel(central);
    legend->setObjectName(QStringLiteral("boardLegend"));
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
    auto *panel = new QWidget(parent);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(4, 1, 4, 1);
    layout->setSpacing(2);
    auto *selection = new QHBoxLayout;
    selection->setSpacing(4);
    auto *shipLabel = new QLabel(panel);
    shipLabel->setObjectName(QStringLiteral("shipLabel"));
    shipSelector_ = new QComboBox(panel);
    shipSelector_->setObjectName(QStringLiteral("shipSelector"));
    shipLabel->setBuddy(shipSelector_);
    // One item per canonical identity; cruiser/submarine stay distinct.
    for (const auto &definition : kFleetDefinitions) {
        shipSelector_->addItem(QIcon(visual::shipPixmap(definition.type)), shipName(definition.type));
    }
    shipSelector_->setIconSize(QSize(45, 16));
    // Limit the size hint, not the actual text: popup entries and the selected
    // item's tooltip remain complete even at narrow VGA widths.
    shipSelector_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    shipSelector_->setMinimumContentsLength(10);
    shipSelector_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    shipSelector_->setMinimumWidth(110);
    orientationLabel_ = new QLabel(panel);
    orientationLabel_->setObjectName(QStringLiteral("orientationLabel"));
    rotateButton_ = new QPushButton(panel);
    rotateButton_->setObjectName(QStringLiteral("rotateButton"));
    removeButton_ = new QPushButton(panel);
    removeButton_->setObjectName(QStringLiteral("removeButton"));
    selection->addWidget(shipLabel);
    selection->addWidget(shipSelector_, 1);
    selection->addWidget(orientationLabel_);
    selection->addWidget(rotateButton_);
    selection->addWidget(removeButton_);
    layout->addLayout(selection);

    auto *actions = new QHBoxLayout;
    actions->setSpacing(4);
    autoButton_ = new QPushButton(panel);
    autoButton_->setObjectName(QStringLiteral("autoPlaceButton"));
    clearButton_ = new QPushButton(panel);
    clearButton_->setObjectName(QStringLiteral("clearFleetButton"));
    startButton_ = new QPushButton(panel);
    startButton_->setObjectName(QStringLiteral("startBattleButton"));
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

/*
 * On short displays the roster count and log can share a single row. The
 * log retains two visible lines and its entire scrollable history. Wider and
 * taller desktop layouts retain the original vertically stacked panel.
 */
void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (!battlePanel_ || !phasePanels_) return;
    auto *layout = qobject_cast<QBoxLayout *>(battlePanel_->layout());
    if (!layout) return;
    const bool compact = event->size().height() <= 440;
    const auto direction = compact ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom;
    if (layout->direction() == direction) return;
    layout->setDirection(direction);
    layout->setStretch(0, compact ? 2 : 0);
    layout->setStretch(1, compact ? 3 : 0);
    phasePanels_->updateGeometry();
}

QWidget *MainWindow::createBattlePanel(QWidget *parent)
{
    auto *panel = new QWidget(parent);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(4, 1, 4, 1);
    layout->setSpacing(2);
    fleetCounts_ = new QLabel(panel);
    fleetCounts_->setObjectName(QStringLiteral("fleetCounts"));
    fleetCounts_->setAlignment(Qt::AlignCenter);
    fleetCounts_->setWordWrap(true);
    layout->addWidget(fleetCounts_);

    battleLog_ = new QPlainTextEdit(panel);
    battleLog_->setObjectName(QStringLiteral("battleLog"));
    battleLog_->setReadOnly(true);
    battleLog_->setLineWrapMode(QPlainTextEdit::NoWrap);
    battleLog_->setMaximumBlockCount(static_cast<int>(GameEngine::kHistoryCapacity));
    // A scrollable log must not impose its unconstrained preferred width on
    // the window. Keep the whole history accessible by scrolling.
    battleLog_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    // Keep both square boards large even at the documented minimum size.
    // Keep a scrollable chronological record but budget only two visible
    // lines; the board, not the log, receives all spare vertical space.
    battleLog_->setFixedHeight(2 * battleLog_->fontMetrics().lineSpacing() + 10);
    layout->addWidget(battleLog_);
    return panel;
}

QString MainWindow::turnStatus() const
{
    switch (game_.phase()) {
    case GamePhase::Deployment:
        return i18n::text("status.deploy");
    case GamePhase::Battle:
        return game_.currentTurn() == PlayerSide::Human
            ? i18n::text("status.human_turn")
            : i18n::text("status.computer_turn").arg(i18n::difficultyName(difficulty_));
    case GamePhase::Finished:
        return game_.winner() == PlayerSide::Human
            ? i18n::text("status.victory")
            : i18n::text("status.defeat");
    }
    return {};
}

QString MainWindow::shotMessage(const ShotReport &report) const
{
    switch (report.outcome) {
    case ShotOutcome::InvalidPlayer: return i18n::text("shot.invalid_player");
    case ShotOutcome::BattleNotActive: return i18n::text("shot.inactive");
    case ShotOutcome::WrongTurn: return i18n::text("shot.wrong_turn");
    case ShotOutcome::InvalidCoordinate: return i18n::text("shot.outside");
    case ShotOutcome::FleetIncomplete: return i18n::text("shot.incomplete");
    case ShotOutcome::FleetDestroyed: return i18n::text("shot.destroyed");
    case ShotOutcome::AlreadyTargeted: return i18n::text("shot.repeated");
    case ShotOutcome::Miss: return i18n::text("cell.miss");
    case ShotOutcome::Hit: return i18n::text("cell.hit");
    case ShotOutcome::Sunk:
        if (report.sunkShip) {
            return i18n::text("shot.sunk_ship").arg(shipName(report.sunkShip->type()))
                .arg(report.sunkShip->length());
        }
        return i18n::text("cell.sunk");
    }
    return i18n::text("shot.rejected");
}

void MainWindow::appendLastShot()
{
    // The engine records only accepted shots. Format that same public record;
    // do not maintain another mutable shot history in the controller.
    const auto count = game_.shotCount();
    if (count != 0U) {
        appendShot(count - 1U);
    }
}

void MainWindow::appendShot(std::size_t index)
{
    const auto record = game_.historyAt(index);
    if (!record) {
        return;
    }
    const auto actor = record->attacker == PlayerSide::Human ? i18n::text("actor.human") : i18n::text("actor.computer");
    battleLog_->appendPlainText(i18n::text("battle.log_entry")
        .arg(static_cast<int>(index + 1U))
        .arg(actor, BoardWidget::coordinateLabel(record->target), shotMessage(record->report)));
}

bool MainWindow::submitShot(PlayerSide side, Coordinate target)
{
    // Revalidate every requested move through the real engine, including
    // duplicate/out-of-turn coordinates; rejected moves must not be logged.
    const auto report = game_.fire(side, target);
    if (!report.accepted()) {
        statusBar()->showMessage(shotMessage(report));
        if (side == PlayerSide::Human) sound_->play(visual::SoundManager::Cue::Invalid);
        return false;
    }
    appendLastShot();
    refreshGame();
    const auto actor = side == PlayerSide::Human ? i18n::text("actor.human") : i18n::text("actor.computer");
    const auto summary = i18n::text("battle.shot_summary")
        .arg(actor, BoardWidget::coordinateLabel(target), shotMessage(report));
    if (game_.phase() == GamePhase::Finished) {
        computerTimer_->stop(); // No retaliation after a winning shot.
        completedUtc_ = QDateTime::currentDateTimeUtc();
        humanBoard_->clearInteraction();
        enemyBoard_->clearInteraction();
        QString finalMessage = i18n::text("battle.final_summary").arg(summary, turnStatus());
        if (!recordCurrentMatch()) finalMessage += QStringLiteral("  ") + i18n::text("history.write_failed");
        statusBar()->showMessage(finalMessage);
    } else {
        statusBar()->showMessage(summary);
    }
    // Presentation follows the accepted engine transaction; animation completion
    // does not drive the turn timer, commit damage or consume random numbers.
    auto *board = side == PlayerSide::Human ? enemyBoard_ : humanBoard_;
    board->showShot(target, report.outcome);
    sound_->acceptedShot(report.outcome, game_.winner(), game_.currentTurn() == PlayerSide::Human);
    if (game_.winner()) humanBoard_->animateResult(*game_.winner() == PlayerSide::Human);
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
        statusBar()->showMessage(i18n::text("ai.no_target"));
        return;
    }
    // The identical GameEngine::fire path applies damage and alternates turns.
    // Do not retry rejected shots: a rejection would indicate an invariant error.
    if (!submitShot(PlayerSide::Computer, *target)) {
        statusBar()->showMessage(i18n::text("ai.rejected"));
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
    case ShipType::AircraftCarrier: return i18n::text("ship.carrier");
    case ShipType::Battleship: return i18n::text("ship.battleship");
    case ShipType::Cruiser: return i18n::text("ship.cruiser");
    case ShipType::Submarine: return i18n::text("ship.submarine");
    case ShipType::Destroyer: return i18n::text("ship.destroyer");
    }
    return i18n::text("ship.unknown");
}

QString MainWindow::placementMessage(PlacementResult result) const
{
    switch (result) {
    case PlacementResult::Success: return i18n::text("placement.valid");
    case PlacementResult::InvalidShipType: return i18n::text("placement.ship_type");
    case PlacementResult::InvalidOrientation: return i18n::text("placement.orientation");
    case PlacementResult::AlreadyPlaced: return i18n::text("placement.already_placed");
    case PlacementResult::OutOfBounds: return i18n::text("placement.outside");
    case PlacementResult::Overlap: return i18n::text("placement.overlap");
    case PlacementResult::InvalidPlayer: return i18n::text("placement.invalid_owner");
    case PlacementResult::DeploymentClosed: return i18n::text("placement.closed");
    }
    return i18n::text("placement.invalid");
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
    refreshFleetStrips();
    const bool fighting = game_.phase() == GamePhase::Battle;
    humanBoard_->setActiveTurn(fighting && game_.currentTurn() == PlayerSide::Computer);
    enemyBoard_->setActiveTurn(fighting && game_.currentTurn() == PlayerSide::Human);
    const bool editing = game_.phase() == GamePhase::Deployment;
    {
        // Rewriting the labels must not invoke selectionChanged recursively.
        const QSignalBlocker blocker(shipSelector_);
        for (std::size_t i = 0; i < kFleetDefinitions.size(); ++i) {
            const auto &definition = kFleetDefinitions[i];
            const bool placed = own && own->shipOfType(definition.type);
            shipSelector_->setItemText(static_cast<int>(i),
                i18n::text("deployment.ship_item").arg(shipName(definition.type))
                .arg(definition.length).arg(placed ? i18n::text("deployment.placed") : i18n::text("deployment.not_placed")));
        }
    }
    shipSelector_->setToolTip(shipSelector_->currentText());
    orientationLabel_->setText(orientation_ == Orientation::Horizontal
        ? i18n::text("deployment.horizontal") : i18n::text("deployment.vertical"));
    shipSelector_->setEnabled(editing);
    rotateButton_->setEnabled(editing && selectedShip().has_value());
    const auto selected = selectedShip();
    removeButton_->setEnabled(editing && own && selected && own->shipOfType(*selected));
    clearButton_->setEnabled(editing && own && own->deployedShipCount() != 0U);
    autoButton_->setEnabled(editing);
    startButton_->setEnabled(editing && own && own->isFleetComplete());

    if (editing) {
        phaseLabel_->setText(i18n::text("deployment.progress")
            .arg(static_cast<int>(own ? own->deployedShipCount() : 0U))
            .arg(static_cast<int>(kFleetShipCount)));
    } else {
        phaseLabel_->setText(turnStatus());
    }
    // Keep the active level visible at every phase. It is immutable after
    // confirmation, including while a computer turn or modal reset is pending.
    phaseLabel_->setText(i18n::text("status.phase_difficulty").arg(phaseLabel_->text(), i18n::difficultyName(difficulty_)));
    difficultyActions_->setEnabled(editing && !resetting_ && !closing_);
    // Restored difficulty can differ from the last explicitly selected preference.
    const char *checked = difficulty_ == Difficulty::Easy ? "easyDifficultyAction"
        : difficulty_ == Difficulty::Medium ? "mediumDifficultyAction" : "hardDifficultyAction";
    findChild<QAction *>(QString::fromLatin1(checked))->setChecked(true);
    const bool managementAllowed = !resetting_ && !closing_;
    findChild<QAction *>(QStringLiteral("restartAction"))->setEnabled(managementAllowed && !editing);
    findChild<QAction *>(QStringLiteral("saveAction"))->setEnabled(managementAllowed);
    findChild<QAction *>(QStringLiteral("resumeAction"))->setEnabled(managementAllowed);
    findChild<QAction *>(QStringLiteral("historyAction"))->setEnabled(managementAllowed);
    findChild<QAction *>(QStringLiteral("audioVisualAction"))->setEnabled(managementAllowed);
    phasePanels_->setCurrentWidget(editing ? deploymentPanel_ : battlePanel_);
    // Enemy remaining ships is a public count derived only from sunk reports.
    const auto sunk = target ? std::count_if(target->sunkShips.begin(), target->sunkShips.end(),
        [](const auto &ship) { return ship.has_value(); }) : 0;
    fleetCounts_->setText(i18n::text("battle.log") + QStringLiteral("  |  ") + i18n::text("battle.fleet_counts")
        .arg(static_cast<int>(own ? own->remainingShipCount() : 0U))
        .arg(static_cast<int>(kFleetShipCount) - static_cast<int>(sunk)));
    phasePanels_->updateGeometry();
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
        statusBar()->showMessage(i18n::text("deployment.rotated"));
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
    statusBar()->showMessage(i18n::text("status.cell_details")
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
        statusBar()->showMessage(i18n::text("deployment.instructions"));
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
        statusBar()->showMessage(i18n::text("deployment.placement_error").arg(shipName(*type), placementMessage(result)));
        refreshPreview();
        sound_->play(visual::SoundManager::Cue::Invalid);
        return;
    }
    if (!wasPlaced) {
        selectNextUndeployed();
    }
    refreshGame();
    humanBoard_->animatePlacement(origin);
    sound_->play(visual::SoundManager::Cue::Placement);
    statusBar()->showMessage(i18n::text("deployment.placement_done")
        .arg(shipName(*type), wasPlaced ? i18n::text("deployment.moved_verb") : i18n::text("deployment.placed_verb"),
             BoardWidget::coordinateLabel(origin)));
}

void MainWindow::removeSelected()
{
    const auto type = selectedShip();
    if (type && game_.removeShip(PlayerSide::Human, *type)) {
        refreshGame();
        statusBar()->showMessage(i18n::text("deployment.removed").arg(shipName(*type)));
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
        const auto *own = game_.boardForOwner(PlayerSide::Human);
        if (own) for (const auto &d : kFleetDefinitions)
            if (const auto *ship = own->shipOfType(d.type)) humanBoard_->animatePlacement(ship->origin());
        sound_->play(visual::SoundManager::Cue::Placement);
        statusBar()->showMessage(i18n::text("deployment.auto_success"));
    } else {
        statusBar()->showMessage(i18n::text("deployment.auto_failure"));
    }
}

void MainWindow::clearPlacement()
{
    if (game_.clearFleet(PlayerSide::Human)) {
        resetSelection();
        refreshGame();
        statusBar()->showMessage(i18n::text("deployment.cleared"));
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
        statusBar()->showMessage(i18n::text("deployment.start_failure"));
        return;
    }
    hovered_ = {};
    humanBoard_->clearInteraction();
    enemyBoard_->clearInteraction();
    refreshGame();
    battleLog_->clear();
    sound_->clearTransient();
    sound_->play(visual::SoundManager::Cue::Sonar);
    statusBar()->showMessage(turnStatus());
}

void MainWindow::resetSelection()
{
    sound_->clearTransient();
    const QSignalBlocker blocker(shipSelector_);
    shipSelector_->setCurrentIndex(0);
    orientation_ = Orientation::Horizontal;
    hovered_ = {};
    humanBoard_->clearInteraction();
    enemyBoard_->clearInteraction();
}

bool MainWindow::beginManagement()
{
    if (resetting_ || closing_) return false;
    // Nested modal event loops must not consume an old computer turn.
    resetting_ = true;
    computerTimer_->stop();
    sound_->setSuspended(true);
    humanBoard_->clearEffects();
    enemyBoard_->clearEffects();
    difficultyActions_->setEnabled(false);
    return true;
}

void MainWindow::endManagement()
{
    resetting_ = false;
    if (closing_) return;
    sound_->setSuspended(false);
    refreshGame();
    scheduleComputerTurn();
}

bool MainWindow::confirmDiscard(const char *title, const char *body)
{
    QMessageBox question(QMessageBox::Question, i18n::text(title), i18n::text(body),
        QMessageBox::Yes | QMessageBox::No, this);
    question.setDefaultButton(QMessageBox::No);
    question.button(QMessageBox::Yes)->setText(i18n::text("common.yes"));
    question.button(QMessageBox::No)->setText(i18n::text("common.no"));
    return question.exec() == QMessageBox::Yes;
}

void MainWindow::restoreSessionUi(const std::optional<persistence::LastDecision> &last)
{
    heatmapDialog_->clearObservations();
    battleLog_->clear();
    resetSelection();
    // Rebuild history and sanitized views, never display raw enemy geometry.
    for (std::size_t i = 0; i < game_.shotCount(); ++i) {
        appendShot(i);
        if (const auto record = game_.historyAt(i))
            (record->attacker == PlayerSide::Human ? enemyBoard_ : humanBoard_)->setLastShot(record->target);
    }
    refreshGame();
    if (difficulty_ == Difficulty::Hard && last)
        heatmapDialog_->recordDecision(last->before, last->target);
    statusBar()->showMessage(turnStatus());
}

void MainWindow::requestNewGame()
{
    if (!beginManagement()) return;
    const auto *own = game_.boardForOwner(PlayerSide::Human);
    if (game_.phase() != GamePhase::Finished
        && ((own && own->deployedShipCount() != 0U) || game_.phase() != GamePhase::Deployment)
        && !confirmDiscard("game.new_title", "game.new_confirm")) {
        endManagement();
        return;
    }
    if (!closing_) {
        game_.reset();
        sessionId_ = persistence::newSessionId();
        completedUtc_ = {};
        restoreSessionUi();
    }
    endManagement();
    if (!closing_) statusBar()->showMessage(i18n::text("game.new_status"));
}

void MainWindow::requestRestart()
{
    if (game_.phase() == GamePhase::Deployment || !beginManagement()) return;
    if (confirmDiscard("game.restart_title", "game.restart_confirm") && !closing_) {
        if (const auto restarted = persistence::restartBattle(game_)) {
            game_ = *restarted;
            sessionId_ = persistence::newSessionId();
            completedUtc_ = {};
            // Continue the independent RNG stream, rather than replaying
            // exactly the same random tie-breaks from the previous attempt.
            restoreSessionUi();
        }
    }
    endManagement();
}

bool MainWindow::saveToFile(const QString &path) const
{
    return persistence::saveSession(path, {game_, difficulty_, rng_, targetingRng_,
        sessionId_, std::nullopt, completedUtc_});
}

bool MainWindow::resumeFromFile(const QString &path)
{
    const auto restored = persistence::loadSession(path);
    if (!restored || closing_) return false;
    // Commit only after complete validation. Invalid input never stops the
    // timer, changes difficulty, reveals a board, or clears the active log.
    computerTimer_->stop();
    game_ = restored->game;
    difficulty_ = restored->difficulty;
    rng_ = restored->placementRng;
    targetingRng_ = restored->targetingRng;
    sessionId_ = restored->id;
    completedUtc_ = restored->completedUtc;
    restoreSessionUi(restored->lastDecision);
    scheduleComputerTurn();
    QString message = i18n::text("game.resumed");
    if (!recordCurrentMatch()) message += QStringLiteral("  ") + i18n::text("history.write_failed");
    statusBar()->showMessage(message);
    return true;
}

void MainWindow::requestSave()
{
    if (!beginManagement()) return;
    const auto suggested = QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
        .filePath(QStringLiteral("battleships-save.json"));
    QFileDialog chooser(this, i18n::text("game.save_title"), QFileInfo(suggested).absolutePath(),
        i18n::text("game.file_filter"));
    chooser.setAcceptMode(QFileDialog::AcceptSave);
    chooser.setFileMode(QFileDialog::AnyFile);
    chooser.setDefaultSuffix(QStringLiteral("json"));
    chooser.selectFile(suggested);
    const auto path = chooser.exec() == QDialog::Accepted ? chooser.selectedFiles().value(0) : QString();
    // Save while the timer is still paused; even a slow filesystem cannot
    // advance the game underneath the checkpoint.
    const bool saved = !path.isEmpty() && !closing_ && saveToFile(path);
    endManagement();
    if (!path.isEmpty() && !closing_)
        statusBar()->showMessage(i18n::text(saved ? "game.saved" : "game.save_failed"));
}

void MainWindow::requestResume()
{
    if (!beginManagement()) return;
    const auto path = QFileDialog::getOpenFileName(this, i18n::text("game.resume_title"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), i18n::text("game.file_filter"));
    if (path.isEmpty() || closing_) {
        endManagement();
        return;
    }
    const auto *own = game_.boardForOwner(PlayerSide::Human);
    if ((game_.phase() == GamePhase::Battle || (game_.phase() == GamePhase::Deployment
        && own && own->deployedShipCount() != 0))
        && !confirmDiscard("game.resume_title", "game.resume_confirm")) {
        endManagement();
        return;
    }
    const bool loaded = !closing_ && resumeFromFile(path);
    endManagement();
    if (!closing_ && !loaded) statusBar()->showMessage(i18n::text("game.resume_failed"));
}

bool MainWindow::recordCurrentMatch()
{
    if (!persistent_ || game_.phase() != GamePhase::Finished) return true;
    auto match = persistence::completedMatch(game_, difficulty_, sessionId_);
    if (!match) return false;
    match->completedUtc = completedUtc_;
    return persistence::recordMatch(preferences::historyPath(), *match);
}

void MainWindow::showHistory()
{
    if (!beginManagement()) return;
    // Retry any failed completion write, e.g. a temporary file lock.
    const bool recorded = recordCurrentMatch();
    const auto records = persistence::loadHistory(preferences::historyPath());
    if (records) showHistoryDialog(this, *records);
    endManagement();
    if (!records || !recorded) statusBar()->showMessage(i18n::text(
        !records ? "history.read_failed" : "history.write_failed"));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Both shutdown and New Game must invalidate pending computer actions.
    closing_ = true;
    sound_->shutdown();
    humanBoard_->clearEffects();
    enemyBoard_->clearEffects();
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
    statusBar()->showMessage(i18n::text("status.cell_details")
        .arg(board.accessibleName(), BoardWidget::coordinateLabel(coordinate),
             board.cellDescription(coordinate)));
}

void MainWindow::createMenus()
{
    auto *gameMenu = menuBar()->addMenu(QString());
    gameMenu->setObjectName(QStringLiteral("gameMenu"));

    auto *newGameAction = gameMenu->addAction(QString());
    newGameAction->setObjectName(QStringLiteral("newGameAction"));
    newGameAction->setShortcut(QKeySequence(QKeySequence::New));
    connect(newGameAction, &QAction::triggered, this, &MainWindow::requestNewGame);

    auto *restart = gameMenu->addAction(QString());
    restart->setObjectName(QStringLiteral("restartAction"));
    connect(restart, &QAction::triggered, this, &MainWindow::requestRestart);
    gameMenu->addSeparator();
    auto *save = gameMenu->addAction(QString());
    save->setObjectName(QStringLiteral("saveAction"));
    save->setShortcut(QKeySequence(QKeySequence::Save));
    connect(save, &QAction::triggered, this, &MainWindow::requestSave);
    auto *resume = gameMenu->addAction(QString());
    resume->setObjectName(QStringLiteral("resumeAction"));
    resume->setShortcut(QKeySequence(QKeySequence::Open));
    connect(resume, &QAction::triggered, this, &MainWindow::requestResume);
    auto *history = gameMenu->addAction(QString());
    history->setObjectName(QStringLiteral("historyAction"));
    connect(history, &QAction::triggered, this, &MainWindow::showHistory);
    gameMenu->addSeparator();

    auto *exitAction = gameMenu->addAction(QString());
    exitAction->setObjectName(QStringLiteral("exitAction"));
    exitAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    auto *settingsMenu = menuBar()->addMenu(QString());
    settingsMenu->setObjectName(QStringLiteral("settingsMenu"));
    auto *difficultyMenu = settingsMenu->addMenu(QString());
    difficultyMenu->setObjectName(QStringLiteral("difficultyMenu"));
    difficultyActions_ = new QActionGroup(this);
    difficultyActions_->setExclusive(true);
    // Stable IDs keep GUI tests independent of translated captions.
    const auto addDifficulty = [this, difficultyMenu](Difficulty level, const char *name) {
        auto *action = difficultyMenu->addAction(QString());
        action->setObjectName(QString::fromLatin1(name));
        action->setCheckable(true);
        difficultyActions_->addAction(action);
        action->setChecked(level == difficulty_);
        connect(action, &QAction::triggered, this, [this, level]() { selectDifficulty(level); });
    };
    addDifficulty(Difficulty::Easy, "easyDifficultyAction");
    addDifficulty(Difficulty::Medium, "mediumDifficultyAction");
    addDifficulty(Difficulty::Hard, "hardDifficultyAction");

    auto *languageMenu = settingsMenu->addMenu(QString());
    languageMenu->setObjectName(QStringLiteral("languageMenu"));
    auto *languageActions = new QActionGroup(this);
    languageActions->setExclusive(true);
    const auto addLanguage = [this, languageMenu, languageActions](
        i18n::Language language, const char *objectName) {
        auto *action = languageMenu->addAction(QString());
        action->setObjectName(QString::fromLatin1(objectName));
        action->setCheckable(true);
        languageActions->addAction(action);
        action->setChecked(language == i18n::currentLanguage());
        connect(action, &QAction::triggered, this, [this, language]() { selectLanguage(language); });
    };
    addLanguage(i18n::Language::English, "englishLanguageAction");
    addLanguage(i18n::Language::Turkish, "turkishLanguageAction");

    settingsMenu->addSeparator();
    auto *avAction = settingsMenu->addAction(QString());
    avAction->setObjectName(QStringLiteral("audioVisualAction"));
    connect(avAction, &QAction::triggered, this, &MainWindow::showAudioVisual);
    heatmapAction_ = settingsMenu->addAction(QString());
    heatmapAction_->setObjectName(QStringLiteral("heatmapAction"));
    heatmapDialog_ = new HeatmapDialog(this);
    connect(heatmapAction_, &QAction::triggered, this, &MainWindow::showHeatmap);

    auto *helpMenu = menuBar()->addMenu(QString());
    helpMenu->setObjectName(QStringLiteral("helpMenu"));

    auto *rulesAction = helpMenu->addAction(QString());
    rulesAction->setObjectName(QStringLiteral("rulesAction"));
    connect(rulesAction, &QAction::triggered, this, &MainWindow::showRules);

    auto *aboutAction = helpMenu->addAction(QString());
    aboutAction->setObjectName(QStringLiteral("aboutAction"));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
}


void MainWindow::selectLanguage(i18n::Language language)
{
    // No engine transition, target selection, or timer manipulation occurs.
    i18n::setLanguage(language);
    retranslateUi();
    if (!i18n::savePreferredLanguage()) {
        statusBar()->showMessage(i18n::text("language.save_failed"));
    }
}

void MainWindow::retranslateUi()
{
    setWindowTitle(i18n::text("app.title"));
    humanBoard_->setAccessibleName(i18n::text("board.human"));
    enemyBoard_->setAccessibleName(i18n::text("board.enemy"));

    // The object names identify existing widgets, not their visible captions.
    const auto label = [this](const char *name, const char *id) {
        findChild<QLabel *>(QString::fromLatin1(name))->setText(i18n::text(id));
    };
    const auto menu = [this](const char *name, const char *id) {
        findChild<QMenu *>(QString::fromLatin1(name))->setTitle(i18n::text(id));
    };
    const auto action = [this](const char *name, const char *id) {
        findChild<QAction *>(QString::fromLatin1(name))->setText(i18n::text(id));
    };
    label("humanBoardHeading", "board.human");
    label("enemyBoardHeading", "board.enemy");
    label("boardLegend", "board.legend");
    label("shipLabel", "deployment.ship_label");
    deploymentPanel_->setAccessibleName(i18n::text("deployment.title"));
    battlePanel_->setAccessibleName(i18n::text("battle.log"));
    shipSelector_->setAccessibleName(i18n::text("deployment.ship_selection"));
    rotateButton_->setText(i18n::text("deployment.rotate"));
    removeButton_->setText(i18n::text("deployment.remove"));
    autoButton_->setText(i18n::text("deployment.auto"));
    autoButton_->setToolTip(i18n::text("deployment.auto_tip"));
    clearButton_->setText(i18n::text("deployment.clear"));
    startButton_->setText(i18n::text("deployment.start"));
    startButton_->setToolTip(i18n::text("deployment.start_tip"));
    battleLog_->setAccessibleName(i18n::text("battle.log_accessible"));

    menu("gameMenu", "menu.game");
    menu("settingsMenu", "menu.settings");
    menu("helpMenu", "menu.help");
    menu("difficultyMenu", "menu.difficulty");
    menu("languageMenu", "menu.language");
    action("newGameAction", "menu.new");
    findChild<QAction *>(QStringLiteral("newGameAction"))->setStatusTip(i18n::text("menu.new_tip"));
    action("restartAction", "menu.restart");
    action("saveAction", "menu.save");
    action("resumeAction", "menu.resume");
    action("historyAction", "menu.history");
    action("exitAction", "menu.exit");
    action("easyDifficultyAction", "difficulty.easy");
    action("mediumDifficultyAction", "difficulty.medium");
    action("hardDifficultyAction", "difficulty.hard");
    action("englishLanguageAction", "language.english");
    action("turkishLanguageAction", "language.turkish");
    action("audioVisualAction", "menu.av");
    heatmapAction_->setText(i18n::text("menu.heatmap"));
    action("rulesAction", "menu.rules");
    action("aboutAction", "menu.about");

    // Reformat accepted moves from the existing engine history. The old
    // strings are presentation only, and never parsed or fed back to the AI.
    battleLog_->clear();
    for (std::size_t i = 0; i < game_.shotCount(); ++i) {
        appendShot(i);
    }
    statusBar()->showMessage(turnStatus());
    refreshGame();
    heatmapDialog_->retranslateUi();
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
    if (persistent_ && !preferences::saveDifficulty(difficulty_))
        statusBar()->showMessage(i18n::text("difficulty.save_failed"));
}

/*
 * Preserve the original Help dialogue and obtain the board dimensions, ship
 * count and lengths from the new shared domain constants. The remainder of
 * the rules explains the selectable computer strategies.
 */
void MainWindow::showRules()
{
    QMessageBox dialog(QMessageBox::Information, i18n::text("help.rules_title"),
        i18n::text("help.rules_body")
            // Keep the existing translatable rules help, but derive numerical
            // values from the core instead of maintaining a second rule table.
            .arg(battleships::kBoardRows)
            .arg(battleships::kBoardColumns)
            .arg(static_cast<int>(battleships::kFleetShipCount))
            .arg(battleships::shipLength(battleships::ShipType::AircraftCarrier))
            .arg(battleships::shipLength(battleships::ShipType::Battleship))
            .arg(battleships::shipLength(battleships::ShipType::Cruiser))
            .arg(battleships::shipLength(battleships::ShipType::Submarine))
            .arg(battleships::shipLength(battleships::ShipType::Destroyer)), QMessageBox::Ok, this);
    dialog.button(QMessageBox::Ok)->setText(i18n::text("common.ok"));
    dialog.exec();
}

void MainWindow::showAbout()
{
    QMessageBox dialog(QMessageBox::Information, i18n::text("help.about_title"),
        i18n::text("help.about_body")
            .arg(QCoreApplication::applicationVersion()), QMessageBox::Ok, this);
    dialog.button(QMessageBox::Ok)->setText(i18n::text("common.ok"));
    dialog.exec();
}

void MainWindow::applyAudioVisual()
{
    sound_->setPreferences(av_);
    humanBoard_->setAnimationsEnabled(av_.animations);
    enemyBoard_->setAnimationsEnabled(av_.animations);
}

void MainWindow::showAudioVisual()
{
    if (!beginManagement()) return;
    const auto chosen = visual::editPreferences(this, av_);
    bool saved = true;
    if (chosen && !closing_) {
        av_ = *chosen;
        applyAudioVisual();
        if (persistent_) saved = preferences::saveAudioVisual(av_);
    }
    endManagement();
    if (!saved) statusBar()->showMessage(i18n::text("av.save_failed"));
}

void MainWindow::refreshFleetStrips()
{
    using Status = visual::FleetStrip::Status;
    const auto *own = game_.boardForOwner(PlayerSide::Human);
    const auto target = game_.targetingView(PlayerSide::Human);
    std::array<Status,kFleetShipCount> friendly{}, enemy{};
    QStringList friendlyText, enemyText;
    for (std::size_t i = 0; i < kFleetDefinitions.size(); ++i) {
        const auto type = kFleetDefinitions[i].type;
        const auto *ship = own ? own->shipOfType(type) : nullptr;
        const bool ownSunk = ship && humanBoard_->displayedCell(ship->origin()) == BoardWidget::DisplayCell::Sunk;
        const bool enemySunk = target && target->sunkShips[i].has_value();
        friendly[i] = ownSunk ? Status::Sunk : ship ? Status::Placed : Status::Available;
        enemy[i] = enemySunk ? Status::Sunk : Status::Public;
        friendlyText << shipName(type) + QStringLiteral(": ") + i18n::text(ownSunk ? "cell.sunk"
            : ship ? "deployment.placed" : "deployment.not_placed");
        enemyText << shipName(type) + QStringLiteral(": ") + i18n::text(enemySunk ? "cell.sunk" : "av.remaining");
    }
    humanFleet_->setStatuses(friendly);
    enemyFleet_->setStatuses(enemy);
    humanFleet_->setToolTip(friendlyText.join(QStringLiteral("\n")));
    enemyFleet_->setToolTip(enemyText.join(QStringLiteral("\n")));
    humanFleet_->setAccessibleName(i18n::text("board.human") + QStringLiteral(": ") + friendlyText.join(QStringLiteral(", ")));
    enemyFleet_->setAccessibleName(i18n::text("board.enemy") + QStringLiteral(": ") + enemyText.join(QStringLiteral(", ")));
}
