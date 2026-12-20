#ifndef BATTLESHIPS_PLACEMENTSTRATEGY_H
#define BATTLESHIPS_PLACEMENTSTRATEGY_H

#include "targetselection.h"

namespace battleships {

/**
 * @brief Two public-observation heatmaps for independent hypothetical placements.
 *
 * Each compatible placement contributes one count to every Unknown segment.
 * The second map counts only placements containing an unresolved Hit.
 */
struct PlacementScores
{
    TargetScores all{};
    TargetScores followingHit{};
    // Each compatible origin/orientation counts once, irrespective of how
    // many untested cells it covers. The array uses canonical fleet slots.
    std::array<int, kFleetShipCount> compatiblePlacements{};
    std::array<int, kFleetShipCount> hitSupportingPlacements{};

    /**
     * @brief Decide whether unresolved-hit evidence supports any target.
     * @return True when the hit-supported score map has a positive cell.
     */
    [[nodiscard]] bool usesHitSupport() const noexcept;

    /**
     * @brief Return the exact score grid used by Hard targeting.
     * @return Borrowed reference to followingHit when supported, otherwise all.
     * The reference remains valid only while this analysis object lives.
     */
    [[nodiscard]] const TargetScores &activeScores() const noexcept;
};

/**
 * @brief Hard AI: score possible placements of each remaining ship identity.
 *
 * Enumerates in-bounds horizontal/vertical placements consistent with known
 * Miss, Hit and Sunk observations. This is a placement-count heuristic, not
 * a normalized posterior probability or a full joint fleet reconstruction.
 */
class PlacementStrategy final : public ComputerStrategy
{
public:
    /**
     * @brief Enumerate compatible placements of each not-yet-sunk ship type.
     * @param view Public shot grid and confirmed sunk identities.
     * @return Count maps for all placements and hit-supporting placements.
     */
    [[nodiscard]] PlacementScores scorePlacements(const TargetingView &view) const;

    /**
     * @brief Prioritize the highest hit-support count, otherwise total count.
     * @param view Public targeting observations.
     * @param rng Independently seeded generator used to break equal scores.
     * @return A legal Unknown coordinate, or nullopt if none remains.
     */
    [[nodiscard]] std::optional<Coordinate> selectTarget(
        const TargetingView &view, std::mt19937 &rng) const override;
};

} // namespace battleships

#endif // BATTLESHIPS_PLACEMENTSTRATEGY_H
