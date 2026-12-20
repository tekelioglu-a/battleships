#include "jsonfile.h"
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>

namespace battleships::persistence {

std::optional<QJsonObject> readJson(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > kMaxJsonBytes) return std::nullopt;
    // Read one extra byte to detect growth after checking size.
    const auto bytes = file.read(kMaxJsonBytes + 1);
    if (file.error() != QFileDevice::NoError || bytes.size() > kMaxJsonBytes) return std::nullopt;
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) return std::nullopt;
    return document.object();
}

bool writeJson(const QString &path, const QJsonObject &object)
{
    const auto bytes = QJsonDocument(object).toJson(QJsonDocument::Indented);
    if (bytes.size() > kMaxJsonBytes) return false;
    QSaveFile file(path);
    // Never use the direct-write fallback: a failed save must not truncate
    // the previous checkpoint. Commit replaces the destination atomically.
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) return false;
    return file.commit();
}

} // namespace battleships::persistence
