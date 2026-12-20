#include "randomstrategy.h"
#include "targetselection.h"

namespace battleships {

/*
 * Give every unknown square the same score. The shared selector preserves
 * Stage 8's row-major enumeration and uniform random selection, including
 * its seeded behaviour on a given standard library.
 */
std::optional<Coordinate> RandomStrategy::selectTarget(
    const TargetingView &view, std::mt19937 &rng) const
{
    return selectBestTarget(view, TargetScores{}, rng);
}

} // namespace battleships
