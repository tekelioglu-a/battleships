#ifndef BATTLESHIPS_SESSIONSTORE_H
#define BATTLESHIPS_SESSIONSTORE_H

#include "gameengine.h"
#include "difficulty.h"

#include <QString>
#include <QDateTime>
#include <optional>
#include <random>

namespace battleships::persistence {

/** @brief Historical public observation reconstructed during replay. */
struct LastDecision
{
    TargetingView before;
    Coordinate target;
};

/** @brief Entire resumable session, separate from GUI presentation. */
struct Session
{
    GameEngine game;
    Difficulty difficulty = kDefaultDifficulty;
    std::mt19937 placementRng;
    std::mt19937 targetingRng;
    QString id; // Immutable match identifier; restart creates a new identity.
    std::optional<LastDecision> lastDecision;
    QDateTime completedUtc; // Valid only in Finished phase.
};

/** @brief Generate a new unique attempt identity. */
[[nodiscard]] QString newSessionId();

/** @brief Validate a serialized unique identity. */
[[nodiscard]] bool validSessionId(const QString &id);

/**
 * @brief Save an engine snapshot, RNG streams and difficulty atomically.
 * @param path User-selected local JSON file.
 * @param session Snapshot of the live session.
 * @return True only when the entire file was committed.
 */
[[nodiscard]] bool saveSession(const QString &path, const Session &session);

/**
 * @brief Read and validate a complete session without affecting the live game.
 * @param path User-selected JSON file.
 * @return Restored session or nullopt on any validation/IO error.
 */
[[nodiscard]] std::optional<Session> loadSession(const QString &path);

/**
 * @brief Recreate legal original fleets, without any damage or history.
 * @param original Engine supplying the two fleet geometries.
 * @return Fresh started game for complete fleets; nullopt for incomplete fleets.
 */
[[nodiscard]] std::optional<GameEngine> restartBattle(const GameEngine &original);

} // namespace battleships::persistence
#endif
