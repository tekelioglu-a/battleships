#ifndef BATTLESHIPS_BOARDWIDGET_H
#define BATTLESHIPS_BOARDWIDGET_H

#include "board.h"
#include "visualeffects.h"

#include <QPointF>
#include <QRect>
#include <QString>
#include <QWidget>

#include <array>
#include <optional>

class QEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;

/**
 * @brief A reusable, read-only visual presentation of a naval board.
 *
 * The widget owns a detached display snapshot, never a writable Board or
 * GameEngine pointer. Both the owner and enemy use this same class. The caller
 * decides which information to supply; during combat the enemy receives only
 * a TargetingView, and full geometry is supplied only after authorized reveal.
 * Painting and pointer events do not implement placement or combat rules.
 */
class BoardWidget final : public QWidget
{
    Q_OBJECT

public:
    /** @brief All visual states, including the distinct attacker-only Unknown. */
    enum class DisplayCell { Unknown, Water, Ship, Miss, Hit, Sunk };

    /**
     * @brief Construct an initially unknown, responsive visual board.
     * @param parent Optional owning Qt parent widget.
     */
    explicit BoardWidget(QWidget *parent = nullptr);

    /**
     * @brief Replace the snapshot with the player's own complete board view.
     * @param board Authoritative board; its cell states and ship geometry are copied.
     */
    void setOwnerBoard(const battleships::Board &board);

    /**
     * @brief Replace the snapshot with sanitized opponent observations.
     * @param view Detached targeting view; only confirmed sunk geometry is copied.
     *
     * Previously stored owner geometry is replaced, never retained or merely hidden.
     */
    void setTargetingView(const battleships::TargetingView &view);

    /**
     * @brief Render a proposed placement without changing the stored board.
     * @param type Selected fleet identity.
     * @param origin Proposed first cell.
     * @param orientation Candidate direction.
     * @param result Engine validation result; the widget does not decide legality.
     *
     * Invalid out-of-board candidates show their visible portion and an invalid
     * symbol. A targeting-only widget never stores a placement preview.
     */
    void setPlacementPreview(battleships::ShipType type, battleships::Coordinate origin,
        battleships::Orientation orientation, battleships::PlacementResult result);

    /**
     * @brief Remove the transient placement overlay, keeping the board snapshot.
     */
    void clearPlacementPreview();

    /**
     * @brief Clear hover, click selection and preview on a reset or phase change.
     */
    void clearInteraction();

    /** @brief Apply the reduced-motion preference without modifying the snapshot. */
    void setAnimationsEnabled(bool enabled);
    /** @brief Count transient effects for regression tests. */
    [[nodiscard]] std::size_t activeEffectCount() const { return effects_.activeCount(); }
    /** @brief Present a successful placement at its public owner origin. */
    void animatePlacement(battleships::Coordinate origin);
    /** @brief Highlight and animate an accepted shot; rejected outcomes are ignored. */
    void showShot(battleships::Coordinate target, battleships::ShotOutcome outcome);
    /** @brief Restore a persistent last-shot marker without replaying effects. */
    void setLastShot(battleships::Coordinate target);
    /** @brief Present the final result with a short, optional animation. */
    void animateResult(bool won);
    /** @brief Highlight the board receiving the current turn. */
    void setActiveTurn(bool active);
    /** @brief Cancel transient effects without changing interaction or snapshot. */
    void clearEffects();

    /**
     * @brief Inspect the current preview result for testing or controllers.
     * @return Engine result if a preview exists, nullopt otherwise.
     */
    [[nodiscard]] std::optional<battleships::PlacementResult> placementPreviewResult() const;

    /**
     * @brief Return the rectangle occupied by the playable cells (excluding labels).
     * @return Centered square-cell grid, or an empty rectangle if too small.
     */
    [[nodiscard]] QRect gridRect() const;

    /**
     * @brief Calculate a playable cell rectangle from the same geometry as painting.
     * @param coordinate Zero-based board position.
     * @return Cell rectangle, or an empty rectangle if invalid.
     */
    [[nodiscard]] QRect cellRect(battleships::Coordinate coordinate) const;

    /**
     * @brief Convert a widget-local logical pixel position to a board coordinate.
     * @param position Local pixel position, including possible labels/outside positions.
     * @return Valid zero-based coordinate, or an invalid default Coordinate.
     *
     * The right and bottom edges are exclusive, matching array boundaries.
     */
    [[nodiscard]] battleships::Coordinate coordinateAt(const QPointF &position) const;

    /**
     * @brief Inspect the displayed state without obtaining any hidden game state.
     * @param coordinate Board square to inspect.
     * @return Display state, or nullopt if invalid.
     */
    [[nodiscard]] std::optional<DisplayCell> displayedCell(
        battleships::Coordinate coordinate) const;

    /**
     * @brief Count geometry values actually stored for drawing ship silhouettes.
     * @return Number of visible own ships or confirmed sunk opponent ships.
     */
    [[nodiscard]] std::size_t visibleShipCount() const;

    /**
     * @brief Format a valid zero-based coordinate as A1 through J10.
     * @param coordinate Square to format.
     * @return Player-facing label; empty for an invalid coordinate.
     */
    [[nodiscard]] static QString coordinateLabel(battleships::Coordinate coordinate);

    /**
     * @brief Translate a displayed cell into a short human-readable description.
     * @param coordinate Square to describe.
     * @return Display description, or an empty string if invalid.
     */
    [[nodiscard]] QString cellDescription(battleships::Coordinate coordinate) const;

    /**
     * @brief Suggest a comfortable default board size.
     * @return Preferred logical size, including label gutters.
     */
    [[nodiscard]] QSize sizeHint() const override;

    /**
     * @brief Reserve sufficient space for readable square cells and labels.
     * @return Minimum suggested logical size.
     */
    [[nodiscard]] QSize minimumSizeHint() const override;

signals:
    /**
     * @brief Notify the controller of a left-button press inside a playable cell.
     * @param row Zero-based row.
     * @param column Zero-based column.
     */
    void cellClicked(int row, int column);

    /**
     * @brief Notify the controller whenever the hovered cell changes.
     * @param row Zero-based row, or -1 when not over a playable cell.
     * @param column Zero-based column, or -1 when not over a playable cell.
     */
    void cellHovered(int row, int column);

protected:
    /**
     * @brief Draw labels, water, visible ship hulls, shot markers and highlights.
     * @param event Qt's paint event; the painter is clipped to the widget by Qt.
     */
    void paintEvent(QPaintEvent *event) override;

    /**
     * @brief Map mouse movement to a board coordinate and redraw hover feedback.
     * @param event Qt mouse movement in widget-local logical pixels.
     */
    void mouseMoveEvent(QMouseEvent *event) override;

    /**
     * @brief Select a valid cell and emit a signal without changing game state.
     * @param event Qt mouse press; only a left press within the grid is handled.
     */
    void mousePressEvent(QMouseEvent *event) override;

    /**
     * @brief Clear the transient highlight when the pointer leaves the widget.
     * @param event Qt leave event.
     */
    void leaveEvent(QEvent *event) override;

private:
    using Grid = std::array<std::array<DisplayCell, battleships::kBoardColumns>,
                            battleships::kBoardRows>;

    /**
     * @brief Convert a legal owner-facing CellState into a display state.
     * @param state Source engine state.
     * @return Corresponding GUI-only state.
     */
    [[nodiscard]] static DisplayCell fromOwner(battleships::CellState state);

    /**
     * @brief Convert a sanitized opponent cell without retrieving hidden data.
     * @param state Source targeting state.
     * @return Corresponding GUI-only state.
     */
    [[nodiscard]] static DisplayCell fromTarget(battleships::TargetCellState state);

    /**
     * @brief Draw one complete visible hull with a margin inside its occupied cells.
     * @param painter Active widget painter.
     * @param ship Visible immutable geometry.
     */
    void drawShip(QPainter &painter, const battleships::Ship &ship) const;

    /**
     * @brief Draw a non-colour-only shot symbol centered in a square.
     * @param painter Active widget painter.
     * @param square Cell rectangle.
     * @param state Display state; only shot marks are drawn.
     */
    static void drawMark(QPainter &painter, const QRect &square, DisplayCell state);

    /**
     * @brief Draw the visible portion of an engine-validated placement preview.
     * @param painter Active QWidget painter.
     */
    void drawPlacementPreview(QPainter &painter) const;

    /**
     * @brief Change the hover coordinate only when needed, then notify the controller.
     * @param coordinate Valid cell or the invalid coordinate outside the grid.
     */
    void changeHover(battleships::Coordinate coordinate);

    /** @brief Detached parameters of one candidate overlay. */
    struct PlacementPreview
    {
        battleships::ShipType type;
        battleships::Coordinate origin;
        battleships::Orientation orientation;
        battleships::PlacementResult result;
    };

    std::optional<PlacementPreview> preview_{};
    Grid cells_{}; // Unknown is the first enum value: all cells initially unknown.
    std::array<std::optional<battleships::Ship>, battleships::kFleetShipCount>
        visibleShips_{};
    bool ownerView_ = false; // Chooses water appearance independently of hidden data.
    battleships::Coordinate hovered_{};
    battleships::Coordinate selected_{};
    battleships::Coordinate lastShot_{};
    bool activeTurn_ = false;
    battleships::visual::VisualEffects effects_;
};

#endif // BATTLESHIPS_BOARDWIDGET_H
