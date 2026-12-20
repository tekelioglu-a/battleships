#include "windowfit.h"

#include <QGuiApplication>
#include <QScreen>
#include <QWidget>
#include <algorithm>

namespace battleships::visual {

// The available geometry already excludes taskbars. Before a native frame
// exists Qt cannot measure its title bar; reserve a conservative allowance
// so the same code works with Windows and Linux window managers.
void fitToAvailableScreen(QWidget &window, const QSize &preferred)
{
    const auto *screen = window.parentWidget() ? window.parentWidget()->screen()
                                              : QGuiApplication::primaryScreen();
    if (!screen) {
        window.resize(preferred);
        return;
    }
    const QRect available = screen->availableGeometry();
    constexpr int frameWidth = 16;
    constexpr int frameHeight = 40;
    const QSize budget(std::max(1, available.width()-frameWidth),
                       std::max(1, available.height()-frameHeight));
    const QSize target = preferred.boundedTo(budget);
    window.resize(target);
    // Center the first window within the usable screen, not across monitors.
    window.move(available.topLeft() + QPoint((available.width()-target.width()-frameWidth)/2,
                                            (available.height()-target.height()-frameHeight)/2));
}

} // namespace battleships::visual
