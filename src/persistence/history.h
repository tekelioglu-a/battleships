#ifndef BATTLESHIPS_HISTORY_H
#define BATTLESHIPS_HISTORY_H

#include "sessionstore.h"
#include <QDateTime>
#include <QList>

namespace battleships::persistence {

/** @brief One completed human-versus-computer game, independent of language. */
struct MatchRecord
{
    QString id;
    QDateTime completedUtc;
    Difficulty difficulty;
    PlayerSide winner;
    int humanShots;
    int computerShots;
};

/** @brief Aggregate statistics for completed games at a selected difficulty. */
struct MatchStatistics
{
    int games = 0, wins = 0, losses = 0;
    qint64 winningShots = 0; // Sum of human shots only in human victories.
};

/** @brief Derive the finished attempt from validated chronological engine history. */
[[nodiscard]] std::optional<MatchRecord> completedMatch(const GameEngine &game,
    Difficulty difficulty, const QString &id);

/**
 * @brief Load completed matches, rejecting inconsistent or malformed records.
 * @param path Local per-user history JSON file; missing file means empty history.
 * @return Valid records, or nullopt on any read/validation failure.
 */
[[nodiscard]] std::optional<QList<MatchRecord>> loadHistory(const QString &path);

/**
 * @brief Append at most one completed record per unique match ID.
 * @param path Per-user local history JSON file.
 * @param match Completed record.
 * @return True for a committed new record or an already recorded match.
 */
[[nodiscard]] bool recordMatch(const QString &path, const MatchRecord &match);

/** @brief Derive statistics from records rather than maintaining duplicate counters. */
[[nodiscard]] MatchStatistics statistics(const QList<MatchRecord> &matches, Difficulty level);

} // namespace battleships::persistence
#endif
