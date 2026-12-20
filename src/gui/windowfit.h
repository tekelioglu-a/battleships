#ifndef BATTLESHIPS_WINDOWFIT_H
#define BATTLESHIPS_WINDOWFIT_H

#include <QSize>

class QWidget;

namespace battleships::visual {

/**
 * @brief Fit a top-level window's initial client area to its available screen.
 *
 * Reserve space for native decorations, while allowing the user's normal
 * operating-system resize/maximize behaviour afterwards.
 * @param window Constructed top-level widget with its layout installed.
 * @param preferred Desired client size on a sufficiently large monitor.
 */
void fitToAvailableScreen(QWidget &window, const QSize &preferred);

} // namespace battleships::visual
#endif
