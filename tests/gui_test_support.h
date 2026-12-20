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

} // namespace battleships::tests

#endif // BATTLESHIPS_GUI_TEST_SUPPORT_H
