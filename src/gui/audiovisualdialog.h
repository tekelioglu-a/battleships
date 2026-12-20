#ifndef BATTLESHIPS_AUDIOVISUALDIALOG_H
#define BATTLESHIPS_AUDIOVISUALDIALOG_H

#include "preferences.h"
#include <optional>
class QWidget;

namespace battleships::visual {

/**
 * @brief Edit all audiovisual preferences together, without changing live values
 * until the localized dialog is accepted.
 * @param parent Owning application window.
 * @param current Current live preferences.
 * @return Accepted preference set, or nullopt on cancellation.
 */
[[nodiscard]] std::optional<preferences::AudioVisual> editPreferences(
    QWidget *parent, const preferences::AudioVisual &current);

} // namespace battleships::visual
#endif
