#ifndef BATTLESHIPS_HEATMAPDIALOG_H
#define BATTLESHIPS_HEATMAPDIALOG_H

#include "placementstrategy.h"

#include <QDialog>

#include <optional>

class QComboBox;
class QLabel;
class QShowEvent;
class QTableWidget;

/**
 * @brief Read-only inspector of the Hard computer's public targeting scores.
 *
 * A detached snapshot is sufficient to recompute every numerical score.
 * The dialog never accepts a Board, GameEngine, RNG or a firing callback.
 * Keeping the latest pre-shot observation allows the actual decision to be
 * reviewed even after the new shot result changes the current heatmap.
 */
class HeatmapDialog final : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief Construct a modeless analysis window with a labelled 10 x 10 grid.
     * @param parent Main game window, which owns this dialog.
     */
    explicit HeatmapDialog(QWidget *parent = nullptr);

    /**
     * @brief Replace the live public observation after an accepted action.
     * @param view Computer's detached targeting view of the human fleet.
     */
    void setObservations(const battleships::TargetingView &view);

    /**
     * @brief Save the observation and chosen target of one accepted AI shot.
     * @param before Computer targeting view immediately before firing.
     * @param target Coordinate actually selected and accepted by the engine.
     */
    void recordDecision(const battleships::TargetingView &before,
        battleships::Coordinate target);

    /**
     * @brief Clear both observations and close the inspector on reset/closure.
     * Does not modify the game or consume any random numbers.
     */
    void clearObservations();

    /** @brief Translate existing widgets and scores without losing observations. */
    void retranslateUi();

protected:
    /**
     * @brief Repaint using the latest snapshot even if updated while hidden.
     * @param event Qt show event.
     */
    void showEvent(QShowEvent *event) override;

private:
    /**
     * @brief Recompute the pure Stage 9/10 score model and display the chosen map.
     * No sampling occurs; the selected target, if any, is historical.
     */
    void refresh();

    /** @brief Erase all grid cells when no snapshot is available. */
    void clearGrid();

    /** @brief Pre-shot public snapshot paired with an accepted coordinate. */
    struct Decision
    {
        battleships::TargetingView before;
        battleships::Coordinate target;
    };

    std::optional<battleships::TargetingView> current_{};
    std::optional<Decision> last_{};
    QComboBox *snapshotSelector_ = nullptr; // Qt parent hierarchy owns UI objects.
    QComboBox *scoreSelector_ = nullptr;
    QLabel *modeLabel_ = nullptr;
    QLabel *summaryLabel_ = nullptr;
    QLabel *selectionLabel_ = nullptr;
    QLabel *scaleLabel_ = nullptr;
    QTableWidget *grid_ = nullptr;
};

#endif // BATTLESHIPS_HEATMAPDIALOG_H
