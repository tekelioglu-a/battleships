#ifndef BATTLESHIPS_MAINWINDOW_H
#define BATTLESHIPS_MAINWINDOW_H

#include "gameengine.h"
#include "difficulty.h"
#include "localization.h"

#include <QMainWindow>

#include <cstdint>
#include <optional>
#include <random>

class BoardWidget;
class QAction;
class QActionGroup;
class HeatmapDialog;
class QComboBox;
class QLabel;
class QPushButton;
class QPlainTextEdit;
class QStackedWidget;
class QTimer;
class QCloseEvent;

/**
 * @brief Qt presentation and controller for deployment and turn-based combat.
 *
 * The window owns the actual GameEngine. The reusable board widgets receive
 * detached display snapshots. Rules, validation, editing and automatic fleet
 * generation remain in the standard C++ core; only the controller submits
 * actions and coordinate UI state with the game phase.
 */
class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    /**
     * @brief Create an empty deployment game, two boards and fleet controls.
     * @param parent Optional parent widget.
     */
    explicit MainWindow(QWidget *parent = nullptr);

    /**
     * @brief Construct the same production window with explicit independent seeds.
     * @param placementSeed Seed for random fleet deployment.
     * @param targetingSeed Seed for the computer targeting strategy.
     * @param computerDelayMs Nonnegative delay before the computer acts.
     * @param parent Optional parent widget.
     *
     * Repeatable seeds and zero delay allow deterministic end-to-end tests.
     */
    MainWindow(std::uint32_t placementSeed, std::uint32_t targetingSeed,
        int computerDelayMs, QWidget *parent = nullptr);

protected:
    /**
     * @brief Stop pending computer action before closing the game window.
     * @param event Qt close event.
     */
    void closeEvent(QCloseEvent *event) override;

private:
    /**
     * @brief Build the side-by-side board layout and connect coordinate signals.
     */
    void createBoards();

    /**
     * @brief Add and connect the ship-selection and deployment action controls.
     * @param parent Central widget owning the panel.
     * @return Constructed deployment panel for the main layout.
     */
    QWidget *createDeploymentControls(QWidget *parent);

    /**
     * @brief Refresh snapshots, fleet list, counts and phase-dependent controls.
     */
    void refreshGame();

    /**
     * @brief Create the battle phase's live remaining-ship counts and shot log.
     * @param parent Owning stacked widget.
     * @return Battle information panel.
     */
    QWidget *createBattlePanel(QWidget *parent);

    /**
     * @brief Process a click on the opposing board using the engine's fire API.
     * @param row Zero-based target row.
     * @param column Zero-based target column.
     */
    void fireAtEnemy(int row, int column);

    /**
     * @brief Start one owned single-shot timer if it is the computer's turn.
     */
    void scheduleComputerTurn();

    /**
     * @brief Select and submit one computer shot, with lifecycle guards.
     */
    void playComputerTurn();

    /**
     * @brief Submit a shot and update log, snapshots, phase and victory.
     * @param side Attempting shooter.
     * @param target Candidate coordinate.
     * @return True if the engine accepted the shot.
     */
    [[nodiscard]] bool submitShot(battleships::PlayerSide side,
        battleships::Coordinate target);

    /**
     * @brief Format the public result of an accepted or rejected shot.
     * @param report Result including announced sunk geometry, if any.
     * @return Localized outcome including sunk identity and length.
     */
    [[nodiscard]] QString shotMessage(const battleships::ShotReport &report) const;

    /**
     * @brief Append a newly accepted move from authoritative public history.
     */
    void appendLastShot();

    /** @brief Format one accepted history record in the current language.
     * @param index Zero-based index in the authoritative history.
     */
    void appendShot(std::size_t index);

    /**
     * @brief Return persistent instructions matching the current phase/turn.
     * @return Localized guidance or final result.
     */
    [[nodiscard]] QString turnStatus() const;

    /**
     * @brief Read the selected canonical fleet identity from the combo box.
     * @return Selected identity, or nullopt if there is no valid selection.
     */
    [[nodiscard]] std::optional<battleships::ShipType> selectedShip() const;

    /**
     * @brief Translate a fleet identity for the selection list and status text.
     * @param type Canonical ship identity.
     * @return Localized ship name.
     */
    [[nodiscard]] QString shipName(battleships::ShipType type) const;

    /**
     * @brief Translate an exact engine placement validation result.
     * @param result Result from the core placement transaction.
     * @return Human-readable validation feedback.
     */
    [[nodiscard]] QString placementMessage(battleships::PlacementResult result) const;

    /**
     * @brief Synchronize the proposal orientation with a newly selected identity.
     */
    void selectionChanged();

    /**
     * @brief Select the following undeployed identity, wrapping if needed.
     */
    void selectNextUndeployed();

    /**
     * @brief Toggle the proposed orientation only, without editing live geometry.
     */
    void rotateSelected();

    /**
     * @brief Pass the current hover candidate to the engine, then render its result.
     */
    void refreshPreview();

    /**
     * @brief Process a coordinate hover on the player's own board.
     * @param row Zero-based row or -1 outside the grid.
     * @param column Zero-based column or -1 outside the grid.
     */
    void hoverOwnBoard(int row, int column);

    /**
     * @brief Submit one selected ship placement/repositioning request.
     * @param row Zero-based row.
     * @param column Zero-based column.
     */
    void placeSelected(int row, int column);

    /**
     * @brief Return the selected deployed ship to the available fleet.
     */
    void removeSelected();

    /**
     * @brief Replace the current human fleet with a complete randomized fleet.
     */
    void autoPlace();

    /**
     * @brief Clear the entire human fleet during deployment.
     */
    void clearPlacement();

    /**
     * @brief Validate complete human fleet, auto-deploy opponent and start battle.

     */
    void confirmFleet();

    /**
     * @brief Start a fresh deployment, with confirmation before discarding work.
     */
    void requestNewGame();

    /**
     * @brief Reset the proposal and interaction state after clearing or a new game.
     */
    void resetSelection();

    /**
     * @brief Show a read-only coordinate from either board outside placement.
     * @param board Source board widget.
     * @param row Zero-based row or -1 outside the grid.
     * @param column Zero-based column or -1 outside the grid.
     */
    void describeCell(const BoardWidget &board, int row, int column);

    /**
     * @brief Create the Game, Settings and Help menus and connect actions.
     */
    void createMenus();

    /** @brief Apply a language preference immediately and persist it.
     * @param language Selected interface language.
     */
    void selectLanguage(battleships::i18n::Language language);

    /** @brief Translate existing controls and history without changing the game. */
    void retranslateUi();

    /**
     * @brief Present the optional read-only inspector in a Hard battle.
     */
    void showHeatmap();

    /**
     * @brief Send current public observations and maintain inspector availability.
     */
    void refreshHeatmap();

    /**
     * @brief Select the strategy for the current deployment only.
     * @param difficulty Requested policy; ignored outside deployment.
     */
    void selectDifficulty(battleships::Difficulty difficulty);

    /**
     * @brief Translate a difficulty into its visible label.
     * @param difficulty Policy being displayed.
     * @return Localized level name.
     */
    [[nodiscard]] QString difficultyName(battleships::Difficulty difficulty) const;

    /**
     * @brief Display the game rules using the shared domain constants.
     */
    void showRules();

    /**
     * @brief Display the application version and current development stage.
     */
    void showAbout();

    battleships::GameEngine game_; // Single authoritative live game.
    std::mt19937 rng_; // Independent placement stream for both fleets.
    std::mt19937 targetingRng_; // Separate targeting stream, never exposes deployment seed.
    battleships::Difficulty difficulty_ = battleships::kDefaultDifficulty; // Locked after Start Battle.
    HeatmapDialog *heatmapDialog_ = nullptr; // Read-only, Qt-owned.
    QAction *heatmapAction_ = nullptr;
    QActionGroup *difficultyActions_ = nullptr; // Exclusive radio actions, Qt-owned.
    QTimer *computerTimer_ = nullptr; // Owned single-shot timer for exactly one computer turn.
    bool resetting_ = false; // Prevent nested confirmation from advancing combat.
    bool closing_ = false; // No computer actions after close.
    battleships::Orientation orientation_ = battleships::Orientation::Horizontal;
    battleships::Coordinate hovered_{};

    BoardWidget *humanBoard_ = nullptr; // Owned by Qt's parent hierarchy.
    BoardWidget *enemyBoard_ = nullptr;
    QStackedWidget *phasePanels_ = nullptr;
    QWidget *deploymentPanel_ = nullptr;
    QWidget *battlePanel_ = nullptr;
    QLabel *fleetCounts_ = nullptr;
    QPlainTextEdit *battleLog_ = nullptr;
    QComboBox *shipSelector_ = nullptr;
    QLabel *phaseLabel_ = nullptr;
    QLabel *orientationLabel_ = nullptr;
    QPushButton *rotateButton_ = nullptr;
    QPushButton *removeButton_ = nullptr;
    QPushButton *autoButton_ = nullptr;
    QPushButton *clearButton_ = nullptr;
    QPushButton *startButton_ = nullptr;
};

#endif // BATTLESHIPS_MAINWINDOW_H
