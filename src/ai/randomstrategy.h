#ifndef BATTLESHIPS_RANDOMSTRATEGY_H
#define BATTLESHIPS_RANDOMSTRATEGY_H

#include "computerstrategy.h"

namespace battleships {

/**
 * @brief Easy AI: choose uniformly among the currently unknown squares.
 *
 * No state is cached between decisions and no preference is given to hits,
 * neighbours, sunk geometry or any other information. The existing shot marks
 * in the supplied targeting view prevent repeat shots.
 */
class RandomStrategy final : public ComputerStrategy
{
public:
    /**
     * @brief Enumerate unknown cells and choose one with equal probability.
     * @param view Public attack observations.
     * @param rng Independently seeded targeting random engine.
     * @return Selected available coordinate, or nullopt for an exhausted board.
     */
    [[nodiscard]] std::optional<Coordinate> selectTarget(
        const TargetingView &view, std::mt19937 &rng) const override;
};

} // namespace battleships

#endif // BATTLESHIPS_RANDOMSTRATEGY_H
