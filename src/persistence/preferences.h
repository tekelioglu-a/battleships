#ifndef BATTLESHIPS_PREFERENCES_H
#define BATTLESHIPS_PREFERENCES_H

#include "difficulty.h"
#include <QSettings>
#include <QString>

namespace battleships::preferences {

/** @brief Obtain the shared per-user INI settings; callers may disable system fallback. */
[[nodiscard]] QSettings settings();

/** @brief Load the last explicitly chosen difficulty; invalid/missing means Medium. */
[[nodiscard]] Difficulty loadDifficulty();

/** @brief Persist a preferred difficulty.
 * @param level Valid strategy identity.
 * @return True if the settings write succeeded.
 */
[[nodiscard]] bool saveDifficulty(Difficulty level);

/**
 * @brief Independent, per-user presentation preferences.
 * These are never included in saved game state or AI decisions.
 */
struct AudioVisual
{
    bool sound = true;
    int volume = 70;
    bool ambient = false;
    bool animations = true;
};

/** @brief Read saved presentation preferences, with safe defaults. */
[[nodiscard]] AudioVisual loadAudioVisual();

/** @brief Write presentation preferences in the existing per-user INI file. */
[[nodiscard]] bool saveAudioVisual(const AudioVisual &value);

/** @brief Return the local history file beside the per-user settings. */
[[nodiscard]] QString historyPath();

/** @brief Return a stable, language-independent identifier for a valid difficulty. */
[[nodiscard]] QString difficultyKey(Difficulty level);

/** @brief Parse a stable difficulty identifier, rejecting unknown values. */
[[nodiscard]] std::optional<Difficulty> parseDifficulty(const QString &key);

} // namespace battleships::preferences

#endif
