#include "boardwidget.h"
#include "localization.h"
#include "visualassets.h"

#include <QColor>
#include <QEvent>
#include <QFont>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QSizePolicy>

#include <algorithm>

using battleships::Coordinate;
using battleships::kBoardColumns;
using battleships::kBoardRows;

namespace {

// A fixed logical-pixel coordinate gutter preserves readable labels while
// reclaiming the full former cell-width gutter for play on small displays.
constexpr int margin = 2;
constexpr int labelGutter = 20;
constexpr int preferredCell = 44;
constexpr int minimumCell = 17;

} // namespace

BoardWidget::BoardWidget(QWidget *parent)
    : QWidget(parent), effects_(this)
{
    connect(&effects_, &battleships::visual::VisualEffects::changed, this, [this] { update(); });
    // Mouse movement must be delivered even with no button held.
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAccessibleName(battleships::i18n::text("board.name"));
}

BoardWidget::DisplayCell BoardWidget::fromOwner(battleships::CellState state)
{
    // Explicit mapping avoids depending on enum numeric representations.
    using State = battleships::CellState;
    switch (state) {
    case State::Water: return DisplayCell::Water;
    case State::Ship: return DisplayCell::Ship;
    case State::Miss: return DisplayCell::Miss;
    case State::Hit: return DisplayCell::Hit;
    case State::Sunk: return DisplayCell::Sunk;
    }
    return DisplayCell::Unknown;
}

BoardWidget::DisplayCell BoardWidget::fromTarget(battleships::TargetCellState state)
{
    // TargetCellState deliberately has no Ship value.
    using State = battleships::TargetCellState;
    switch (state) {
    case State::Unknown: return DisplayCell::Unknown;
    case State::Miss: return DisplayCell::Miss;
    case State::Hit: return DisplayCell::Hit;
    case State::Sunk: return DisplayCell::Sunk;
    }
    return DisplayCell::Unknown;
}

void BoardWidget::setOwnerBoard(const battleships::Board &board)
{
    // Obtain a value snapshot first; no Board pointer survives the call.
    const auto states = board.cellStates();
    for (std::size_t row = 0; row < states.size(); ++row) {
        for (std::size_t column = 0; column < states[row].size(); ++column) {
            cells_[row][column] = fromOwner(states[row][column]);
        }
    }
    // Immutable Ship values are copied by fleet identity, including sunk hulls.
    visibleShips_ = {};
    for (std::size_t i = 0; i < visibleShips_.size(); ++i) {
        const auto *ship = board.shipOfType(battleships::kFleetDefinitions[i].type);
        if (ship) {
            visibleShips_[i] = *ship;
        }
    }
    ownerView_ = true;
    update(); // Schedule a repaint; never call paintEvent() directly.
}

void BoardWidget::setTargetingView(const battleships::TargetingView &view)
{
    for (std::size_t row = 0; row < view.cells.size(); ++row) {
        for (std::size_t column = 0; column < view.cells[row].size(); ++column) {
            cells_[row][column] = fromTarget(view.cells[row][column]);
        }
    }
    // Replace—not append to—the geometry. An old full owner snapshot cannot leak.
    visibleShips_ = view.sunkShips;
    ownerView_ = false;
    preview_.reset(); // A target view must never display a placement overlay.
    update();
}

void BoardWidget::setPlacementPreview(battleships::ShipType type, Coordinate origin,
    battleships::Orientation orientation, battleships::PlacementResult result)
{
    // A proposal is a presentation-only value. The controller supplied the
    // real legality decision; the view validates only inputs needed to draw.
    if (!ownerView_ || !origin.isValid() || battleships::shipLength(type) == 0
        || !battleships::isValidOrientation(orientation)) {
        clearPlacementPreview();
        return;
    }
    preview_ = PlacementPreview{type, origin, orientation, result};
    update();
}

void BoardWidget::clearPlacementPreview()
{
    if (preview_) {
        preview_.reset();
        update();
    }
}

void BoardWidget::clearInteraction()
{
    preview_.reset();
    hovered_ = {};
    selected_ = {};
    lastShot_ = {};
    effects_.clear();
    update();
}

void BoardWidget::setAnimationsEnabled(bool enabled) { effects_.setEnabled(enabled); }
void BoardWidget::clearEffects() { effects_.clear(); }
void BoardWidget::animatePlacement(Coordinate origin)
{
    if (ownerView_) effects_.start(battleships::visual::Effect::Placement, origin);
}
void BoardWidget::setLastShot(Coordinate target)
{
    lastShot_ = target;
    update();
}
void BoardWidget::showShot(Coordinate target, battleships::ShotOutcome outcome)
{
    using battleships::visual::Effect;
    using battleships::ShotOutcome;
    if (!target.isValid()) return;
    Effect effect;
    switch (outcome) {
    case ShotOutcome::Miss: effect = Effect::Miss; break;
    case ShotOutcome::Hit: effect = Effect::Hit; break;
    case ShotOutcome::Sunk: effect = Effect::Sunk; break;
    default: return;
    }
    setLastShot(target);
    effects_.start(effect, target);
}
void BoardWidget::animateResult(bool won)
{
    effects_.start(won ? battleships::visual::Effect::Victory : battleships::visual::Effect::Defeat);
}
void BoardWidget::setActiveTurn(bool active)
{
    if (activeTurn_ != active) {
        activeTurn_ = active;
        update();
    }
}

std::optional<battleships::PlacementResult> BoardWidget::placementPreviewResult() const
{
    return preview_ ? std::optional<battleships::PlacementResult>{preview_->result}
                    : std::nullopt;
}

QSize BoardWidget::sizeHint() const
{
    return {preferredCell * kBoardColumns + labelGutter + 2 * margin,
            preferredCell * kBoardRows + labelGutter + 2 * margin};
}

QSize BoardWidget::minimumSizeHint() const
{
    return {minimumCell * kBoardColumns + labelGutter + 2 * margin,
            minimumCell * kBoardRows + labelGutter + 2 * margin};
}

QRect BoardWidget::gridRect() const
{
    const QRect area = contentsRect().adjusted(margin, margin, -margin, -margin);
    // Fit the smaller axis with an integer cell side; never stretch a square.
    const int side = std::min((area.width() - labelGutter) / kBoardColumns,
                              (area.height() - labelGutter) / kBoardRows);
    if (side <= 0) {
        return {};
    }
    const int labelledWidth = side * kBoardColumns + labelGutter;
    const int labelledHeight = side * kBoardRows + labelGutter;
    // Center both the playable cells and the label gutters as a single unit.
    const int x = area.x() + (area.width() - labelledWidth) / 2 + labelGutter;
    const int y = area.y() + (area.height() - labelledHeight) / 2 + labelGutter;
    return {x, y, side * kBoardColumns, side * kBoardRows};
}

QRect BoardWidget::cellRect(Coordinate coordinate) const
{
    const QRect grid = gridRect();
    if (!coordinate.isValid() || grid.isEmpty()) {
        return {};
    }
    const int side = grid.width() / kBoardColumns;
    return {grid.x() + coordinate.column * side,
            grid.y() + coordinate.row * side, side, side};
}

Coordinate BoardWidget::coordinateAt(const QPointF &position) const
{
    const QRect grid = gridRect();
    // Half-open bounds exclude label gutters, margins and the far edges.
    // Check before division/cast, including negative or non-finite positions.
    if (grid.isEmpty()
        || !(position.x() >= grid.x() && position.x() < grid.x() + grid.width()
          && position.y() >= grid.y() && position.y() < grid.y() + grid.height())) {
        return {};
    }
    const int side = grid.width() / kBoardColumns;
    return {static_cast<int>((position.y() - grid.y()) / side),
            static_cast<int>((position.x() - grid.x()) / side)};
}

std::optional<BoardWidget::DisplayCell> BoardWidget::displayedCell(Coordinate coordinate) const
{
    if (!coordinate.isValid()) {
        return std::nullopt;
    }
    return cells_[static_cast<std::size_t>(coordinate.row)]
                 [static_cast<std::size_t>(coordinate.column)];
}

std::size_t BoardWidget::visibleShipCount() const
{
    return static_cast<std::size_t>(std::count_if(visibleShips_.begin(), visibleShips_.end(),
        [](const auto &ship) { return ship.has_value(); }));
}

QString BoardWidget::coordinateLabel(Coordinate coordinate)
{
    if (!coordinate.isValid()) {
        return {};
    }
    return QString(QChar(static_cast<ushort>('A' + coordinate.row)))
        + QString::number(coordinate.column + 1);
}

QString BoardWidget::cellDescription(Coordinate coordinate) const
{
    const auto state = displayedCell(coordinate);
    if (!state) {
        return {};
    }
    switch (*state) {
    case DisplayCell::Unknown: return battleships::i18n::text("cell.unknown");
    case DisplayCell::Water: return battleships::i18n::text("cell.water");
    case DisplayCell::Ship: return battleships::i18n::text("cell.ship");
    case DisplayCell::Miss: return battleships::i18n::text("cell.miss");
    case DisplayCell::Hit: return battleships::i18n::text("cell.hit");
    case DisplayCell::Sunk: return battleships::i18n::text("cell.sunk");
    }
    return {};
}

void BoardWidget::drawShip(QPainter &painter, const battleships::Ship &ship) const
{
    const auto last = ship.coordinateAt(ship.length() - 1);
    if (!last) {
        return; // Defensive: legal Ship values always have a last coordinate.
    }

    // Join the first and last cell rectangles, preserving continuous hulls
    // and separately drawn silhouettes for adjacent ships that may touch.
    const QRect firstCell = cellRect(ship.origin());
    const QRect lastCell = cellRect(*last);
    if (firstCell.isEmpty() || lastCell.isEmpty()) {
        return;
    }
    const qreal side = firstCell.width();
    const qreal inset = side * 0.13;
    const QRectF hull = QRectF(firstCell.united(lastCell))
                            .adjusted(inset, inset, -inset, -inset);
    const bool sunk = displayedCell(ship.origin()) == DisplayCell::Sunk;

    // Resource artwork is horizontal; rotate the same cached sprite for a vertical hull.
    const auto &art = battleships::visual::shipPixmap(ship.type(), sunk);
    if (!art.isNull()) {
        const QRectF footprint(firstCell.united(lastCell));
        painter.save();
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.setOpacity(effects_.placementOpacity(ship.origin()));
        if (ship.orientation() == battleships::Orientation::Horizontal) {
            painter.drawPixmap(footprint, art, QRectF(art.rect()));
        } else {
            painter.translate(footprint.center());
            painter.rotate(90);
            painter.drawPixmap(QRectF(-footprint.height()/2, -footprint.width()/2,
                footprint.height(), footprint.width()), art, QRectF(art.rect()));
        }
        painter.restore();
        return;
    }

    // Sunk silhouettes have a darker fill; their white X marks add a shape cue.
    painter.setPen(QPen(sunk ? QColor("#702c35") : QColor("#344b5c"), 1.5));
    painter.setBrush(sunk ? QColor("#93414a") : QColor("#c2cbd2"));
    painter.drawRoundedRect(hull, side * 0.20, side * 0.20);

    // A narrow deck line emphasizes the continuous horizontal/vertical hull.
    painter.setPen(QPen(sunk ? QColor("#c47b81") : QColor("#647b8b"), 1.3));
    if (ship.orientation() == battleships::Orientation::Horizontal) {
        painter.drawLine(QPointF(hull.left() + inset, hull.center().y()),
                         QPointF(hull.right() - inset, hull.center().y()));
    } else {
        painter.drawLine(QPointF(hull.center().x(), hull.top() + inset),
                         QPointF(hull.center().x(), hull.bottom() - inset));
    }
}

void BoardWidget::drawMark(QPainter &painter, const QRect &square, DisplayCell state)
{
    // Symbol shapes (ring vs crossed lines) distinguish outcomes without colour.
    const QPointF center = QRectF(square).center();
    const qreal radius = square.width() * 0.23;
    const qreal stroke = std::max(qreal(1.8), square.width() * 0.09);
    if (state == DisplayCell::Miss) {
        painter.setPen(QPen(QColor("#183e59"), stroke));
        painter.setBrush(QColor("#f4fbff"));
        painter.drawEllipse(center, radius * 0.75, radius * 0.75);
    } else if (state == DisplayCell::Hit || state == DisplayCell::Sunk) {
        // A contrasting outline keeps the X readable on both water and hulls.
        const QColor ink = state == DisplayCell::Sunk ? QColor("#ffffff") : QColor("#ffc16b");
        const QPointF p1(center.x() - radius, center.y() - radius);
        const QPointF p2(center.x() + radius, center.y() + radius);
        const QPointF p3(center.x() - radius, center.y() + radius);
        const QPointF p4(center.x() + radius, center.y() - radius);
        painter.setPen(QPen(QColor("#54282c"), stroke + 2, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(p1, p2);
        painter.drawLine(p3, p4);
        painter.setPen(QPen(ink, stroke, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(p1, p2);
        painter.drawLine(p3, p4);
    }
}

/*
 * For an edge failure, draw only the in-board squares, while marking the
 * proposal invalid. Obtain the candidate length from the core definition.
 * The preview may cover existing hulls translucently, including the ship's
 * former position when the player is repositioning it.
 */
void BoardWidget::drawPlacementPreview(QPainter &painter) const
{
    if (!preview_) {
        return;
    }
    const bool valid = preview_->result == battleships::PlacementResult::Success;
    const int length = battleships::shipLength(preview_->type);
    const QColor edge = valid ? QColor("#83ffce") : QColor("#ff9f9c");
    const QColor fill = valid ? QColor(50, 180, 120, 105) : QColor(231, 86, 91, 120);

    painter.save();
    painter.setClipRect(gridRect());
    painter.setPen(QPen(edge, 2, Qt::DashLine));
    painter.setBrush(fill);
    for (int segment = 0; segment < length; ++segment) {
        Coordinate p = preview_->origin;
        // The anchor and fleet length were validated before storing the preview.
        if (preview_->orientation == battleships::Orientation::Horizontal) {
            p.column += segment;
        } else {
            p.row += segment;
        }
        if (!p.isValid()) {
            continue; // Deliberately clip portions beyond the board.
        }
        painter.drawRect(QRectF(cellRect(p)).adjusted(2, 2, -2, -2));
    }
    // Add a shape cue independent of colour: plus for valid, ! for invalid.
    QFont symbol = font();
    symbol.setBold(true);
    symbol.setPixelSize(std::max(10, cellRect(preview_->origin).width() / 2));
    painter.setFont(symbol);
    painter.setPen(edge);
    painter.drawText(cellRect(preview_->origin), Qt::AlignCenter,
                     valid ? QStringLiteral("+") : QStringLiteral("!"));
    painter.restore();
}

void BoardWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.fillRect(rect(), palette().window());

    const QRect grid = gridRect();
    if (grid.isEmpty()) {
        return;
    }
    const int side = grid.width() / kBoardColumns;

    // Paint a calm sea grid with consistent contrast and subtly alternating cells.
    // The opponent view always uses the same palette regardless of hidden occupancy.
    painter.fillRect(grid, QColor("#173b50"));
    const auto &ocean = battleships::visual::oceanPixmap();
    if (!ocean.isNull()) {
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawPixmap(grid, ocean, ocean.rect());
    }
    painter.fillRect(grid, ownerView_ ? QColor(255,255,255,6) : QColor(0,0,0,18));
    for (int row = 0; row < kBoardRows; ++row) {
        for (int column = 0; column < kBoardColumns; ++column) {
            if ((row + column) % 2) painter.fillRect(cellRect({row,column}), QColor(0,0,0,18));
        }
    }

    // Draw sharp cell lines at shared edges rather than independent rounded cells.
    painter.setPen(QPen(QColor("#6d9ba9"), 1));
    for (int column = 0; column <= kBoardColumns; ++column) {
        const int x = grid.x() + column * side;
        painter.drawLine(x, grid.y(), x, grid.y() + grid.height());
    }
    for (int row = 0; row <= kBoardRows; ++row) {
        const int y = grid.y() + row * side;
        painter.drawLine(grid.x(), y, grid.x() + grid.width(), y);
    }

    // Label columns and rows with the specification's user-facing convention.
    QFont labelFont = font();
    labelFont.setBold(true);
    labelFont.setPixelSize(std::max(10, std::min(14, side / 2)));
    painter.setFont(labelFont);
    painter.setPen(palette().color(QPalette::WindowText));
    for (int column = 0; column < kBoardColumns; ++column) {
        painter.drawText(QRect(grid.x() + column * side, grid.y() - labelGutter, side, labelGutter),
                         Qt::AlignCenter, QString::number(column + 1));
    }
    for (int row = 0; row < kBoardRows; ++row) {
        painter.drawText(QRect(grid.x() - labelGutter, grid.y() + row * side, labelGutter, side),
                         Qt::AlignCenter, coordinateLabel({row, 0}).left(1));
    }

    // Smooth only the hull and marker shapes; the painter uses logical pixels,
    // so Qt handles high-DPI scaling without separate device-pixel calculations.
    painter.setRenderHint(QPainter::Antialiasing, true);
    for (const auto &ship : visibleShips_) {
        if (ship) {
            drawShip(painter, *ship);
        }
    }
    for (int row = 0; row < kBoardRows; ++row) {
        for (int column = 0; column < kBoardColumns; ++column) {
            const Coordinate coordinate{row, column};
            drawMark(painter, cellRect(coordinate), *displayedCell(coordinate));
        }
    }

    effects_.paint(painter, grid);
    if (lastShot_.isValid()) {
        // Four corner brackets identify the latest accepted shot even with motion disabled.
        const QRectF square = QRectF(cellRect(lastShot_)).adjusted(3,3,-3,-3);
        const qreal r = side * .20;
        painter.setPen(QPen(QColor("#ffdc83"), 2));
        for (const qreal x : {square.left(), square.right()}) {
            for (const qreal y : {square.top(), square.bottom()}) {
                painter.drawLine(QPointF(x,y), QPointF(x+(x==square.left()?r:-r),y));
                painter.drawLine(QPointF(x,y), QPointF(x,y+(y==square.top()?r:-r)));
            }
        }
    }
    if (activeTurn_) {
        painter.setPen(QPen(QColor("#b99142"), 3));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(grid).adjusted(0,0,-.5,-.5));
    }

    // The preview is layered above hulls and remains purely graphical.
    drawPlacementPreview(painter);

    // Selection persists after a click; hover is transient. Neither changes cells.
    painter.setBrush(Qt::NoBrush);
    if (selected_.isValid()) {
        painter.setPen(QPen(QColor("#8aebf4"), 2.5));
        painter.drawRect(QRectF(cellRect(selected_)).adjusted(2, 2, -2, -2));
    }
    if (hovered_.isValid()) {
        painter.setPen(QPen(QColor("#e0f4ff"), 1.8, Qt::DashLine));
        painter.drawRect(QRectF(cellRect(hovered_)).adjusted(4, 4, -4, -4));
    }
}

void BoardWidget::changeHover(Coordinate coordinate)
{
    if (hovered_ == coordinate) {
        return; // Avoid repeated signals while the cursor stays in one cell.
    }
    hovered_ = coordinate;
    update();
    emit cellHovered(coordinate.row, coordinate.column);
}

void BoardWidget::mouseMoveEvent(QMouseEvent *event)
{
    changeHover(coordinateAt(event->position()));
    QWidget::mouseMoveEvent(event);
}

void BoardWidget::mousePressEvent(QMouseEvent *event)
{
    const Coordinate coordinate = coordinateAt(event->position());
    if (event->button() == Qt::LeftButton && coordinate.isValid()) {
        selected_ = coordinate;
        update();
        emit cellClicked(coordinate.row, coordinate.column);
        event->accept();
        return;
    }
    // Labels, outside space and other buttons must never submit a square.
    QWidget::mousePressEvent(event);
}

void BoardWidget::leaveEvent(QEvent *event)
{
    changeHover({});
    QWidget::leaveEvent(event);
}
