#ifndef BATTLESHIPS_LOCALIZATION_H
#define BATTLESHIPS_LOCALIZATION_H

#include "difficulty.h"
#include <QString>
#include <QStringList>

namespace battleships::i18n {

/** @brief Supported interface languages, independent of game state. */
enum class Language { English, Turkish };

/** @brief Return the interface language currently in use. */
[[nodiscard]] Language currentLanguage() noexcept;

/** @brief Change the language for subsequent text lookups. */
void setLanguage(Language language) noexcept;

/** @brief Resolve a stable message ID in the current language. */
[[nodiscard]] QString text(const char *id);

/** @brief Resolve an ID for an explicit language, with English fallback. */
[[nodiscard]] QString text(Language language, const char *id);

/** @brief Translate a strategy level without using its displayed name as an identifier. */
[[nodiscard]] QString difficultyName(Difficulty difficulty);

/** @brief Report whether both bundled catalogs are complete and consistent. */
[[nodiscard]] bool catalogsValid();

/** @brief Return all message IDs in the English catalog, in sorted order. */
[[nodiscard]] QStringList messageIds();

/** @brief Read the saved preference; missing or unknown values mean English. */
[[nodiscard]] Language loadPreferredLanguage();

/** @brief Save the current preference; return false if storage fails. */
[[nodiscard]] bool savePreferredLanguage();

} // namespace battleships::i18n

#endif
