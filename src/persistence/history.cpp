#include "history.h"
#include "jsonfile.h"
#include "preferences.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QLockFile>
#include <QSet>

namespace battleships::persistence {
namespace {

/** @brief Validate match count constraints imposed by alternating legal turns. */
bool validMatch(const MatchRecord &match)
{
    const auto winner = match.winner;
    const auto h = match.humanShots, c = match.computerShots;
    return validSessionId(match.id) && match.completedUtc.isValid()
        && !preferences::difficultyKey(match.difficulty).isEmpty()
        && h >= 0 && h <= 100 && c >= 0 && c <= 100
        && ((winner == PlayerSide::Human && h == c + 1 && h >= kFleetOccupiedSquares)
            || (winner == PlayerSide::Computer && h == c && c >= kFleetOccupiedSquares));
}

/** @brief Convert one validated record to a versioned, language-neutral object. */
QJsonObject encode(const MatchRecord &record)
{
    return {{"id", record.id}, {"completedUtc", record.completedUtc.toUTC().toString(Qt::ISODateWithMs)},
        {"difficulty", preferences::difficultyKey(record.difficulty)},
        {"winner", static_cast<int>(record.winner)}, {"humanShots", record.humanShots},
        {"computerShots", record.computerShots}};
}

} // namespace

std::optional<MatchRecord> completedMatch(const GameEngine &game, Difficulty difficulty, const QString &id)
{
    if (game.phase() != GamePhase::Finished || !game.winner()) return std::nullopt;
    MatchRecord match{id, QDateTime::currentDateTimeUtc(), difficulty, *game.winner(), 0, 0};
    for (std::size_t i = 0; i < game.shotCount(); ++i) {
        const auto move = game.historyAt(i);
        if (!move) return std::nullopt;
        if (move->attacker == PlayerSide::Human) ++match.humanShots;
        else ++match.computerShots;
    }
    return validMatch(match) ? std::optional<MatchRecord>{match} : std::nullopt;
}

std::optional<QList<MatchRecord>> loadHistory(const QString &path)
{
    if (!QFileInfo::exists(path)) return QList<MatchRecord>{};
    const auto object = readJson(path);
    if (!object || object->value("format").toString() != QStringLiteral("battleships-history")
        || object->value("schema").toInt(-1) != 1 || !object->value("matches").isArray())
        return std::nullopt;
    QList<MatchRecord> result;
    QSet<QString> ids;
    for (const auto value : object->value("matches").toArray()) {
        const auto row = value.toObject();
        const auto level = preferences::parseDifficulty(row.value("difficulty").toString());
        const auto winner = row.value("winner").toInt(-1);
        if (!level || winner < 0 || winner > 1) return std::nullopt;
        MatchRecord match{row.value("id").toString(),
            QDateTime::fromString(row.value("completedUtc").toString(), Qt::ISODateWithMs),
            *level, static_cast<PlayerSide>(winner), row.value("humanShots").toInt(-1),
            row.value("computerShots").toInt(-1)};
        if (!validMatch(match) || ids.contains(match.id)) return std::nullopt;
        ids.insert(match.id);
        result.append(match);
    }
    return result;
}

bool recordMatch(const QString &path, const MatchRecord &match)
{
    if (!validMatch(match) || !QDir().mkpath(QFileInfo(path).absolutePath())) return false;
    // Lock the read-modify-write operation across application processes.
    // Never overwrite an invalid history, and do not block the UI waiting.
    QLockFile lock(path + QStringLiteral(".lock"));
    if (!lock.tryLock(0)) return false;
    const auto previous = loadHistory(path);
    if (!previous) return false;
    QJsonArray records;
    for (const auto &record : *previous) {
        if (record.id == match.id) return true; // An old save cannot count twice.
        records.append(encode(record));
    }
    records.append(encode(match));
    return writeJson(path, {{"format", QStringLiteral("battleships-history")}, {"schema", 1},
        {"matches", records}});
}

MatchStatistics statistics(const QList<MatchRecord> &matches, Difficulty level)
{
    MatchStatistics result;
    for (const auto &match : matches) {
        if (match.difficulty != level) continue;
        ++result.games;
        if (match.winner == PlayerSide::Human) {
            ++result.wins;
            result.winningShots += match.humanShots;
        } else {
            ++result.losses;
        }
    }
    return result;
}

} // namespace battleships::persistence
