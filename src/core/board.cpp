#include "board.h"

namespace battleships {

/*
 * Check the candidate with no side effects. The result encodes both the
 * failure reason and the legal candidate needed to commit a valid placement.
 * The order of failure checks is documented in Board::canPlaceShip().
 */
Board::PlacementCheck Board::evaluatePlacement(
    ShipType type, Coordinate origin, Orientation orientation) const noexcept
{
    const auto slot = fleetIndex(type);
    if (!slot) {
        return {PlacementResult::InvalidShipType, std::nullopt, 0};
    }

    if (!isValidOrientation(orientation)) {
        return {PlacementResult::InvalidOrientation, std::nullopt, 0};
    }

    // Enforce a quantity of one per fleet identity, not one per length.
    if (ships_[*slot].has_value()) {
        return {PlacementResult::AlreadyPlaced, std::nullopt, 0};
    }

    // Ship is responsible for all coordinate and orientation geometry checks.
    const auto candidate = Ship::create(type, origin, orientation);
    if (!candidate) {
        return {PlacementResult::OutOfBounds, std::nullopt, 0};
    }

    // Only occupied squares must be disjoint. We deliberately do not examine
    // neighboring squares because the Stage 1 rules permit touching ships.
    for (int segment = 0; segment < candidate->length(); ++segment) {
        const auto position = candidate->coordinateAt(segment);
        if (position && shipAt(*position) != nullptr) {
            return {PlacementResult::Overlap, std::nullopt, 0};
        }
    }

    return {PlacementResult::Success, candidate, *slot};
}

/*
 * Public validation is const and delegates to the same function used for
 * actual placement, so a UI preview cannot disagree with insertion rules.
 */
PlacementResult Board::canPlaceShip(
    ShipType type, Coordinate origin, Orientation orientation) const noexcept
{
    return evaluatePlacement(type, origin, orientation).result;
}

/*
 * Mutate exactly one slot after the entire placement passes validation.
 * Failed placement cannot leave behind a partial ship or corrupt a cell.
 */
PlacementResult Board::placeShip(
    ShipType type, Coordinate origin, Orientation orientation) noexcept
{
    const auto check = evaluatePlacement(type, origin, orientation);
    if (check.result != PlacementResult::Success) {
        return check.result; // The original board is untouched.
    }

    // evaluatePlacement's success invariant guarantees a populated candidate
    // and a valid vacant slot. Its geometry was already completely checked.
    ships_[check.slot] = check.candidate;
    return PlacementResult::Success;
}

/*
 * An invalid coordinate is distinct from valid empty water. Optional avoids
 * needlessly creating another enum value for a nonexistent square.
 */
std::optional<CellState> Board::cellState(Coordinate coordinate) const noexcept
{
    if (!coordinate.isValid()) {
        return std::nullopt;
    }

    return shipAt(coordinate) != nullptr ? CellState::Ship : CellState::Water;
}

/*
 * Search the five canonical ship slots. There is no parallel mutable
 * cell-occupancy structure that could become inconsistent with the fleet.
 */
const Ship *Board::shipAt(Coordinate coordinate) const noexcept
{
    if (!coordinate.isValid()) {
        return nullptr;
    }

    for (const auto &ship : ships_) {
        if (ship && ship->occupies(coordinate)) {
            return &*ship; // Pointer refers to the board-owned value.
        }
    }

    return nullptr;
}

/*
 * Map an identity to its canonical slot using the shared fleet table.
 * Reject invalid identities before attempting an array access.
 */
const Ship *Board::shipOfType(ShipType type) const noexcept
{
    const auto slot = fleetIndex(type);
    if (!slot || !ships_[*slot]) {
        return nullptr;
    }

    return &*ships_[*slot];
}

/*
 * Derive a 10 x 10 snapshot for inspection or future rendering. Each loop
 * uses only valid indices and the same cell-state query as individual lookups.
 * The snapshot is returned by value, so editing it cannot change the board.
 */
Board::Grid Board::cellStates() const noexcept
{
    Grid grid{};

    for (int row = 0; row < kBoardRows; ++row) {
        for (int column = 0; column < kBoardColumns; ++column) {
            // Convert to unsigned array indices only after the loop has
            // guaranteed that both are nonnegative and within bounds.
            grid[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)] =
                *cellState(Coordinate{row, column});
        }
    }

    return grid;
}

/*
 * Count actual populated slots rather than maintaining an independent
 * mutable counter that would have to be updated on every placement.
 */
std::size_t Board::deployedShipCount() const noexcept
{
    std::size_t count = 0;
    for (const auto &ship : ships_) {
        if (ship) {
            ++count;
        }
    }

    return count;
}

/*
 * The validated fleet cannot contain overlaps, so the sum of ship lengths
 * is also the exact number of occupied cells.
 */
int Board::occupiedSquareCount() const noexcept
{
    int count = 0;
    for (const auto &ship : ships_) {
        if (ship) {
            count += ship->length();
        }
    }

    return count;
}

/*
 * Each successful placement uses the correct unique fleet slot, so checking
 * that all slots are populated is sufficient to establish completeness.
 */
bool Board::isFleetComplete() const noexcept
{
    return deployedShipCount() == kFleetShipCount;
}

/*
 * Reset the only canonical mutable placement state. All derived cell views
 * and counts consequently become empty without additional work.
 */
void Board::clear() noexcept
{
    for (auto &ship : ships_) {
        ship.reset(); // Destroy the deployed value and release its slot.
    }
}

} // namespace battleships
