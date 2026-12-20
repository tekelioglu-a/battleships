#include "preferences.h"

#include <QFileInfo>
#include <QDir>
#include <algorithm>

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

AudioVisual loadAudioVisual()
{
    auto config = settings();
    config.setFallbacksEnabled(false);
    const auto flag = [&config](const char *key, bool fallback) {
        const auto value = config.value(QString::fromLatin1(key)).toString().trimmed().toLower();
        if (value == QStringLiteral("true") || value == QStringLiteral("1")) return true;
        if (value == QStringLiteral("false") || value == QStringLiteral("0")) return false;
        return fallback;
    };
    AudioVisual result;
    result.sound = flag("audio/enabled", result.sound);
    result.ambient = flag("audio/ambient", result.ambient);
    result.animations = flag("visual/animations", result.animations);
    bool valid = false;
    const int volume = config.value(QStringLiteral("audio/volume"), result.volume).toInt(&valid);
    if (valid) result.volume = std::clamp(volume, 0, 100);
    return result;
}

bool saveAudioVisual(const AudioVisual &value)
{
    auto config = settings();
    config.setFallbacksEnabled(false);
    config.setValue(QStringLiteral("audio/enabled"), value.sound);
    config.setValue(QStringLiteral("audio/volume"), std::clamp(value.volume, 0, 100));
    config.setValue(QStringLiteral("audio/ambient"), value.ambient);
    config.setValue(QStringLiteral("visual/animations"), value.animations);
    config.sync();
    return config.status() == QSettings::NoError;
}

QString historyPath()
{
    auto config = settings();
    return QFileInfo(config.fileName()).dir().filePath(QStringLiteral("battleships-history.json"));
}

} // namespace battleships::preferences
