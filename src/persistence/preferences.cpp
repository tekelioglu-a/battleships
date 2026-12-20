#include "preferences.h"

#include <QFileInfo>
#include <QDir>

namespace battleships::preferences {

QSettings settings()
{
    // Return a prvalue: QSettings is noncopyable. Callers disable fallbacks
    // explicitly to keep the user's preferences independent of machine policy.
    return QSettings(QSettings::IniFormat, QSettings::UserScope,
        QStringLiteral("NavalBattle"), QStringLiteral("battleships"));
}

QString difficultyKey(Difficulty level)
{
    switch (level) {
    case Difficulty::Easy: return QStringLiteral("easy");
    case Difficulty::Medium: return QStringLiteral("medium");
    case Difficulty::Hard: return QStringLiteral("hard");
    }
    return {};
}

std::optional<Difficulty> parseDifficulty(const QString &key)
{
    for (auto level : {Difficulty::Easy, Difficulty::Medium, Difficulty::Hard}) {
        if (key == difficultyKey(level)) return level;
    }
    return std::nullopt;
}

Difficulty loadDifficulty()
{
    auto config = settings();
    config.setFallbacksEnabled(false);
    return parseDifficulty(config.value(QStringLiteral("game/difficulty")).toString())
        .value_or(kDefaultDifficulty);
}

bool saveDifficulty(Difficulty level)
{
    const auto key = difficultyKey(level);
    if (key.isEmpty()) return false;
    auto config = settings();
    config.setFallbacksEnabled(false);
    config.setValue(QStringLiteral("game/difficulty"), key);
    config.sync();
    return config.status() == QSettings::NoError;
}

QString historyPath()
{
    auto config = settings();
    return QFileInfo(config.fileName()).dir().filePath(QStringLiteral("battleships-history.json"));
}

} // namespace battleships::preferences
