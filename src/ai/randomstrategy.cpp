#include "randomstrategy.h"

#include <array>
#include <cstddef>

namespace battleships {

/*
 * Build the finite candidate list from observations. Unlike randomly retrying
 * coordinates, this approach cannot loop indefinitely when almost all cells
 * have been targeted. Uniform selection over the populated prefix gives every
 * remaining cell exactly the same probability.
 */
std::optional<Coordinate> RandomStrategy::selectTarget(
    const TargetingView &view, std::mt19937 &rng) const
{
    constexpr std::size_t capacity =
        static_cast<std::size_t>(kBoardRows) * static_cast<std::size_t>(kBoardColumns);
    std::array<Coordinate, capacity> available{};
    std::size_t count = 0;

    for (int row = 0; row < kBoardRows; ++row) {
        for (int column = 0; column < kBoardColumns; ++column) {
            // All other public states represent previously fired shots.
            if (view.cells[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)]
                == TargetCellState::Unknown) {
                available[count++] = {row, column};
            }
        }
    }

    if (count == 0U) {
        return std::nullopt; // Never construct a distribution with invalid bounds.
    }
    const auto index = std::uniform_int_distribution<std::size_t>(0U, count - 1U)(rng);
    return available[index];
}

} // namespace battleships
