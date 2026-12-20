#ifndef BATTLESHIPS_GUI_TEST_SUPPORT_H
#define BATTLESHIPS_GUI_TEST_SUPPORT_H

#include "boardwidget.h"

#include <QCoreApplication>
#include <QEvent>
#include <QImage>
#include <QMouseEvent>

namespace battleships::tests {

/**
 * @brief Paint the actual widget into a deterministic image without a display.
 * @param board Widget to render, using its current size and state.
 * @return Image in an explicitly selected pixel format.
 */
inline QImage renderBoard(BoardWidget &board)
{
    QImage image(board.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    board.render(&image);
    return image;
}

/**
 * @brief Send a synthetic Qt mouse event directly through the widget event path.
 * @param board Destination widget.
 * @param type Mouse press or move event.
 * @param position Local logical pixel position.
 * @param button Button causing the event, or NoButton for hover.
 */
inline void sendMouse(BoardWidget &board, QEvent::Type type, const QPointF &position,
               Qt::MouseButton button = Qt::NoButton)
{
    const QPointF global = board.mapToGlobal(position);
    QMouseEvent event(type, position, global, button, button, Qt::NoModifier);
    QCoreApplication::sendEvent(&board, &event);
}

/**
 * @brief Drive the genuine widget's mouse hover event.
 * @param board Board receiving the event.
 * @param p Valid coordinate.
 */
inline void hover(BoardWidget &board, Coordinate p)
{
    sendMouse(board, QEvent::MouseMove, QRectF(board.cellRect(p)).center());
}

/**
 * @brief Drive the genuine widget's left-click event.
 * @param board Board receiving the event.
 * @param p Valid coordinate.
 */
inline void clickCell(BoardWidget &board, Coordinate p)
{
    sendMouse(board, QEvent::MouseButtonPress, QRectF(board.cellRect(p)).center(), Qt::LeftButton);
}

/**
 * @brief Capture all visible cells without inspecting the controller's game.
 * @param board Source widget.
 * @return Array of display states from every valid coordinate.
 */
inline std::array<BoardWidget::DisplayCell, 100> snapshot(const BoardWidget &board)
{
    std::array<BoardWidget::DisplayCell, 100> cells{};
    std::size_t i = 0;
    for (int row = 0; row < 10; ++row) {
        for (int column = 0; column < 10; ++column) {
            cells[i++] = board.displayedCell({row, column}).value_or(BoardWidget::DisplayCell::Unknown);
        }
    }
    return cells;
}

} // namespace battleships::tests

#endif // BATTLESHIPS_GUI_TEST_SUPPORT_H
