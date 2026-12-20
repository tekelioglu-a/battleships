#include "hunttargetstrategy.h"
#include "targetselection.h"

#include <algorithm>

namespace battleships {

namespace {

/**
 * @brief Check whether a coordinate contains an unresolved public hit.
 * @param view Public observations.
 * @param position Candidate position, possibly outside the board.
 * @return True only for an in-bounds Hit, not a confirmed Sunk square.
 */
bool isHit(const TargetingView &view, Coordinate position)
{
    return position.isValid()
        && view.cells[position.row][position.column] == TargetCellState::Hit;
}

} // namespace

/*
 * Evaluate every unshot coordinate independently. Orthogonal neighbours
 * rank above checkerboard hunt cells; continuing or bridging aligned hits
 * ranks highest. No geometry is assumed to belong to a single ship.
 */
std::optional<Coordinate> HuntTargetStrategy::selectTarget(
    const TargetingView &view, std::mt19937 &rng) const
{
    constexpr std::array<Coordinate, 4> directions{{
        {-1, 0}, {1, 0}, {0, -1}, {0, 1}
    }};
    TargetScores scores{};
    for (int row = 0; row < kBoardRows; ++row) {
        for (int col = 0; col < kBoardColumns; ++col) {
            if (view.cells[row][col] != TargetCellState::Unknown) {
                continue;
            }

            // Every ship has length at least two, so covers both parities.
            // If preferred parity is exhausted, zero-score cells stay legal.
            int score = (row + col) % 2 == 0 ? 1 : 0;
            for (const auto direction : directions) {
                const Coordinate adjacent{row + direction.row, col + direction.column};
                if (!isHit(view, adjacent)) {
                    continue;
                }
                score = std::max(score, 2); // Follow any unresolved hit first.
                const Coordinate beyond{row + 2 * direction.row, col + 2 * direction.column};
                const Coordinate opposite{row - direction.row, col - direction.column};
                // Extend a contiguous pair or bridge a one-cell gap between hits.
                if (isHit(view, beyond) || isHit(view, opposite)) {
                    score = 3;
                }
            }
            scores[row][col] = score;
        }
    }
    return selectBestTarget(view, scores, rng);
}

} // namespace battleships
