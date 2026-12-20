#ifndef BATTLESHIPS_MAINWINDOW_H
#define BATTLESHIPS_MAINWINDOW_H

#include "gameengine.h"

#include <QMainWindow>

#include <optional>
#include <random>

class BoardWidget;
class QComboBox;
class QLabel;
class QPushButton;

/**
 * @brief Qt presentation and controller for interactive fleet deployment.
 *
 * The window owns the actual GameEngine. The reusable board widgets receive
 * detached display snapshots. Rules, validation, editing and automatic fleet
 * generation remain in the standard C++ core; only the controller submit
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
    void refreshDeployment();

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
     *
     * Stage 7 intentionally does not submit shots or run a computer strategy.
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
     * @brief Create the Game and Help menus and connect their actions.
     */
    void createMenus();

    /**
     * @brief Display the game rules using the shared domain constants.
     */
    void showRules();

    /**
     * @brief Display the application version and current development stage.
     */
    void showAbout();

    battleships::GameEngine game_; // Single authoritative live game.
    std::mt19937 rng_; // Seeded once; consumed by both automatic fleets.
    battleships::Orientation orientation_ = battleships::Orientation::Horizontal;
    battleships::Coordinate hovered_{};

    BoardWidget *humanBoard_ = nullptr; // Owned by Qt's parent hierarchy.
    BoardWidget *enemyBoard_ = nullptr;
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
