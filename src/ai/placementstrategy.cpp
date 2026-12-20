#include "placementstrategy.h"

#include <algorithm>

namespace battleships {

/*
 * Keep the mode decision with the score data, so the real strategy and the
 * educational inspector cannot independently choose different heatmaps.
 */
bool PlacementScores::usesHitSupport() const noexcept
{
    return std::any_of(followingHit.begin(), followingHit.end(),
        [](const auto &row) {
            return std::any_of(row.begin(), row.end(), [](int score) { return score > 0; });
        });
}

const TargetScores &PlacementScores::activeScores() const noexcept
{
    return usesHitSupport() ? followingHit : all;
}


/*
 * Enumerate placements for each unsunk identity independently. Miss and Sunk
 * are occupied by incompatible information, while Hit is genuine evidence.
 * Unknown segments must remain: a completely hit ship would already be sunk.
 * Touching existing sunk rectangles is allowed, exactly as in the real rules.
 */
PlacementScores PlacementStrategy::scorePlacements(const TargetingView &view) const
{
    PlacementScores result{};
    constexpr std::array<Coordinate, 2> axes{{{0, 1}, {1, 0}}};

    for (std::size_t ship = 0; ship < kFleetDefinitions.size(); ++ship) {
        if (view.sunkShips[ship]) {
            continue; // Equal-length identities remain separate fleet members.
        }
        const int length = kFleetDefinitions[ship].length;
        for (int row = 0; row < kBoardRows; ++row) {
            for (int col = 0; col < kBoardColumns; ++col) {
                for (const auto axis : axes) {
                    const Coordinate end{row + (length - 1) * axis.row,
                                         col + (length - 1) * axis.column};
                    if (!end.isValid()) {
                        continue;
                    }
                    bool compatible = true;
                    bool containsHit = false;
                    bool containsUnknown = false;
                    // First validate the entire hypothetical vessel before
                    // awarding a single point; no partial invalid scores.
                    for (int i = 0; i < length; ++i) {
                        const auto state = view.cells[row + i * axis.row][col + i * axis.column];
                        if (state == TargetCellState::Miss || state == TargetCellState::Sunk) {
                            compatible = false;
                            break;
                        }
                        containsHit |= state == TargetCellState::Hit;
                        containsUnknown |= state == TargetCellState::Unknown;
                    }
                    if (!compatible || !containsUnknown) {
                        continue;
                    }
                    // Count each compatible placement once for its identity.
                    // Cell coverage below is a distinct combinatorial count.
                    ++result.compatiblePlacements[ship];
                    if (containsHit) {
                        ++result.hitSupportingPlacements[ship];
                    }
                    for (int i = 0; i < length; ++i) {
                        const int r = row + i * axis.row;
                        const int c = col + i * axis.column;
                        if (view.cells[r][c] == TargetCellState::Unknown) {
                            ++result.all[r][c];
                            if (containsHit) {
                                ++result.followingHit[r][c];
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

/*
 * If a hit-supporting placement exists, try to finish a discovered ship.
 * Otherwise hunt the densest total placement coverage. The shared selector
 * remains legal even for an inconsistent or exhausted observation.
 */
std::optional<Coordinate> PlacementStrategy::selectTarget(
    const TargetingView &view, std::mt19937 &rng) const
{
    const auto scores = scorePlacements(view);
    return selectBestTarget(view, scores.activeScores(), rng);
}

} // namespace battleships
