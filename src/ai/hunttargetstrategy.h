#ifndef BATTLESHIPS_HUNTTARGETSTRATEGY_H
#define BATTLESHIPS_HUNTTARGETSTRATEGY_H

#include "computerstrategy.h"

namespace battleships {

/**
 * @brief Medium AI: checkerboard hunt and orthogonal follow-up on live hits.
 *
 * An aligned run of unresolved hits suggests a direction, but touching ships
 * can create misleading runs. Prefer rather than require the inferred axis.
 * Sunk squares never count as unresolved hits; adjacent Unknowns remain legal.
 */
class HuntTargetStrategy final : public ComputerStrategy
{
public:
    /**
     * @brief Choose an aligned follow-up, adjacent follow-up or hunt square.
     * @param view Restricted public targeting observation.
     * @param rng Caller-owned generator for equal-priority candidates.
     * @return An Unknown coordinate, or nullopt on exhaustion.
     */
    [[nodiscard]] std::optional<Coordinate> selectTarget(
        const TargetingView &view, std::mt19937 &rng) const override;
};

} // namespace battleships

#endif // BATTLESHIPS_HUNTTARGETSTRATEGY_H
