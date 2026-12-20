#include "difficulty.h"
#include "hunttargetstrategy.h"
#include "placementstrategy.h"
#include "randomstrategy.h"

namespace battleships {

/*
 * All policies are stateless; immutable instances can safely be shared across
 * decisions, games and tests. The caller owns its separate random engine.
 */
const ComputerStrategy &strategyFor(Difficulty difficulty)
{
    static const RandomStrategy easy;
    static const HuntTargetStrategy medium;
    static const PlacementStrategy hard;
    switch (difficulty) {
    case Difficulty::Easy: return easy;
    case Difficulty::Medium: return medium;
    case Difficulty::Hard: return hard;
    }
    return easy; // Defensive handling of an invalid explicitly cast enum.
}

} // namespace battleships
