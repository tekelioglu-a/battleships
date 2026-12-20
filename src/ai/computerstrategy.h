#ifndef BATTLESHIPS_COMPUTERSTRATEGY_H
#define BATTLESHIPS_COMPUTERSTRATEGY_H

#include "board.h"

#include <optional>
#include <random>

namespace battleships {

/**
 * @brief Restricted interface for interchangeable computer targeting strategies.
 *
 * A strategy receives only public attack observations, not a Board, GameEngine,
 * fleet-generation seed, or hidden opponent geometry. It proposes a coordinate;
 * the authoritative engine is still responsible for submitting/validating shots.
 */
class ComputerStrategy
{
public:
    /** @brief Permit destruction through the common strategy interface. */
    virtual ~ComputerStrategy() = default;

    /**
     * @brief Propose one remaining untargeted coordinate.
     * @param view Detached public targeting observations for the attacking side.
     * @param rng Caller-owned targeting random engine, independent of placement.
     * @return An available coordinate, or nullopt if every square was targeted.
     */
    [[nodiscard]] virtual std::optional<Coordinate> selectTarget(
        const TargetingView &view, std::mt19937 &rng) const = 0;
};

} // namespace battleships

#endif // BATTLESHIPS_COMPUTERSTRATEGY_H
