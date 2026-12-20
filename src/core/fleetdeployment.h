#ifndef BATTLESHIPS_FLEETDEPLOYMENT_H
#define BATTLESHIPS_FLEETDEPLOYMENT_H

#include "board.h"

#include <optional>
#include <random>

namespace battleships {

/**
 * @brief Generate an entire randomized legal fleet on a fresh board.
 * @param rng Caller-owned random engine; fixed seeds permit reproducible tests.
 * @return Complete board with no shot marks, or nullopt if no arrangement exists.
 *
 * A randomized finite backtracking search uses only Board's placement API.
 * The returned arrangement is not guaranteed uniformly distributed across
 * all possible fleets. No existing board or engine is modified.
 */
[[nodiscard]] std::optional<Board> generateRandomFleet(std::mt19937 &rng);

} // namespace battleships

#endif // BATTLESHIPS_FLEETDEPLOYMENT_H
