#ifndef BATTLESHIPS_TARGETSELECTION_H
#define BATTLESHIPS_TARGETSELECTION_H

#include "computerstrategy.h"

namespace battleships {

/** @brief Nonnegative preference score for each board square. */
using TargetScores = std::array<std::array<int, kBoardColumns>, kBoardRows>;

/**
 * @brief Select uniformly among the highest-scoring Unknown squares.
 * @param view Public observations; only Unknown squares are eligible.
 * @param scores Preference assigned to each coordinate by the strategy.
 * @param rng Caller-owned random engine used to break ties.
 * @return Best eligible coordinate, or nullopt if no Unknown square remains.
 *
 * A zero score is still eligible. This guarantees a legal fallback even if
 * a heuristic cannot explain an observation. Equal scores implement Easy.
 */
[[nodiscard]] std::optional<Coordinate> selectBestTarget(
    const TargetingView &view, const TargetScores &scores, std::mt19937 &rng);

} // namespace battleships

#endif // BATTLESHIPS_TARGETSELECTION_H
