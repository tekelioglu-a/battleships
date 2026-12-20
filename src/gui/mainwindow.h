#ifndef BATTLESHIPS_MAINWINDOW_H
#define BATTLESHIPS_MAINWINDOW_H

#include <QMainWindow>

class BoardWidget;

/**
 * @brief Application window, menus and presentation coordination.
 *
 * The two board instances share one class. This window connects their coordinate
 * events to status feedback; subsequent stages will add deployment and combat.
 */
class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    /**
     * @brief Create the application window and the Stage 6 board demonstration.
     * @param parent Optional parent widget.
     */
    explicit MainWindow(QWidget *parent = nullptr);

private:
    /**
     * @brief Build the side-by-side reusable board layout and connect signals.
     */
    void createBoards();

    /**
     * @brief Use the real engine to generate a read-only sample set of board views.
     * @return Whether the complete sample fleet and shot sequence succeeded.
     */
    [[nodiscard]] bool showBoardDemonstration();

    /**
     * @brief Show the selected or hovered cell without submitting any move.
     * @param board Widget from which the signal originated.
     * @param row Zero-based row or -1 outside the grid.
     * @param column Zero-based column or -1 outside the grid.
     * @param selected True for a left click, false for hover feedback.
     */
    void describeCell(const BoardWidget &board, int row, int column, bool selected);

    /**
     * @brief Create the retained Game and Help menus and connect their actions.
     */
    void createMenus();

    /**
     * @brief Display the game rules using numerical fleet/board values from
     *        the shared model and the existing translatable help text.
     */
    void showRules();

    /**
     * @brief Display the application version and current development stage.
     */
    void showAbout();

    BoardWidget *humanBoard_ = nullptr; // Qt parent hierarchy owns both widgets.
    BoardWidget *enemyBoard_ = nullptr;
};

#endif // BATTLESHIPS_MAINWINDOW_H
