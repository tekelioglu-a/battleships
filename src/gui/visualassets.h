#ifndef BATTLESHIPS_VISUALASSETS_H
#define BATTLESHIPS_VISUALASSETS_H

#include "types.h"
#include <QPixmap>

namespace battleships::visual {

/** @brief Register the packaged audiovisual resources even from a static library. */
void initializeResources();

/**
 * @brief Access the shared cached original transparent ship artwork.
 * @param type Canonical public ship identity.
 * @param sunk Whether the visible ship has been destroyed.
 * @return Cached pixmap; null only if a resource failed to load.
 */
[[nodiscard]] const QPixmap &shipPixmap(ShipType type, bool sunk = false);

/** @brief Access the cached background artwork. */
[[nodiscard]] const QPixmap &oceanPixmap();

/** @brief Shared cache of translucent impact images. */
enum class Sprite { Impact, Splash, Smoke };

/** @brief Access an impact, smoke or splash pixmap by its stable identity. */
[[nodiscard]] const QPixmap &effectPixmap(Sprite kind);

} // namespace battleships::visual
#endif
