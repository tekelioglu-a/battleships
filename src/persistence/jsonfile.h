#ifndef BATTLESHIPS_JSONFILE_H
#define BATTLESHIPS_JSONFILE_H

#include <QJsonObject>
#include <QString>
#include <optional>

namespace battleships::persistence {

/** @brief Maximum supported JSON file size, to bound parsing and allocation. */
inline constexpr qint64 kMaxJsonBytes = 8 * 1024 * 1024;

/** @brief Read a bounded JSON object, rejecting malformed/non-object data. */
[[nodiscard]] std::optional<QJsonObject> readJson(const QString &path);

/** @brief Atomically replace a JSON object without truncating a previous valid file. */
[[nodiscard]] bool writeJson(const QString &path, const QJsonObject &object);

} // namespace battleships::persistence
#endif
