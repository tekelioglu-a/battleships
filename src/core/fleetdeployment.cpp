#include "fleetdeployment.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace battleships {
namespace {

/** @brief One candidate placement (the fleet identity is determined by depth). */
struct Candidate
{
    Coordinate origin;
    Orientation orientation = Orientation::Horizontal;
};

// Every on-board origin has at most two candidate orientations. Keeping this
// fixed upper bound avoids dynamic memory and a duplicated board dimension.
constexpr std::size_t candidateCapacity =
    static_cast<std::size_t>(kBoardRows) * static_cast<std::size_t>(kBoardColumns) * 2U;

/**
 * @brief Search a randomized order of legal candidates for the next identity.
 * @param partial Current legal partial fleet.
 * @param slot Index in the canonical fleet-definition table.
 * @param rng Caller-owned random engine.
 * @return A complete board if a candidate branch succeeds, otherwise nullopt.
 *
 * Every recursive call increases slot; maximum depth is the fleet size.
 * Copies isolate branches so failed placements never alter the parent board.
 */
std::optional<Board> completeFleet(const Board &partial, std::size_t slot, std::mt19937 &rng)
{
    if (slot == kFleetShipCount) {
        return partial; // Every identity has been placed successfully.
    }

    const ShipType type = kFleetDefinitions[slot].type;
    std::array<Candidate, candidateCapacity> candidates{};
    std::size_t count = 0;

    // Enumerate every possible in-board origin and both directions. Do not
    // duplicate geometry rules: ask the existing Board validation function.
    for (int row = 0; row < kBoardRows; ++row) {
        for (int column = 0; column < kBoardColumns; ++column) {
            for (const auto orientation : {Orientation::Horizontal, Orientation::Vertical}) {
                const Coordinate origin{row, column};
                if (partial.canPlaceShip(type, origin, orientation) == PlacementResult::Success) {
                    candidates[count++] = {origin, orientation};
                }
            }
        }
    }

    // Only the populated range is randomized. If a later ship cannot fit,
    // try another branch rather than silently producing an incomplete fleet.
    std::shuffle(candidates.begin(), candidates.begin() + static_cast<std::ptrdiff_t>(count), rng);
    for (std::size_t i = 0; i < count; ++i) {
        const auto candidate = candidates[i];
        Board next = partial;
        if (next.placeShip(type, candidate.origin, candidate.orientation) != PlacementResult::Success) {
            continue; // Defensive: the earlier preview used the same board.
        }
        const auto result = completeFleet(next, slot + 1U, rng);
        if (result) {
            return result;
        }
    }
    return std::nullopt;
}

} // namespace

std::optional<Board> generateRandomFleet(std::mt19937 &rng)
{
    // Always start from a completely empty, unshot board.
    return completeFleet(Board{}, 0U, rng);
}

} // namespace battleships
