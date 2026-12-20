#include "targetselection.h"

#include <limits>

namespace battleships {

/*
 * Share row-major candidate enumeration, eligibility and unbiased tie
 * selection among all three policies. The list is bounded by board capacity
 * and never retries random coordinates.
 */
std::optional<Coordinate> selectBestTarget(
    const TargetingView &view, const TargetScores &scores, std::mt19937 &rng)
{
    constexpr std::size_t capacity =
        static_cast<std::size_t>(kBoardRows) * static_cast<std::size_t>(kBoardColumns);
    std::array<Coordinate, capacity> candidates{};
    std::size_t count = 0;
    int best = std::numeric_limits<int>::min();

    for (int row = 0; row < kBoardRows; ++row) {
        for (int col = 0; col < kBoardColumns; ++col) {
            // Never include an already fired square, regardless of its score.
            if (view.cells[row][col] != TargetCellState::Unknown) {
                continue;
            }
            const int score = scores[row][col];
            if (score > best) {
                best = score;
                count = 0; // Earlier, lower-scoring candidates are irrelevant.
            }
            if (score == best) {
                candidates[count++] = {row, col};
            }
        }
    }
    if (count == 0U) {
        return std::nullopt; // No invalid distribution bounds.
    }
    const auto pick = std::uniform_int_distribution<std::size_t>(0U, count - 1U)(rng);
    return candidates[pick];
}

} // namespace battleships
