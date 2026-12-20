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
 * Remove exactly one immutable value from the canonical fleet array. Do not
 * remove geometry once damage exists: changing occupied squares would otherwise
 * change the meaning of already accepted shot marks.
 */
bool Board::removeShip(ShipType type) noexcept
{
    const auto slot = fleetIndex(type);
    if (!slot || !ships_[*slot] || shotCount() != 0U) {
        return false;
    }
    ships_[*slot].reset();
    return true;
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

    const Ship *ship = shipAt(coordinate);
    if (!wasTargeted(coordinate)) {
        // The owner may inspect unhit ships and unfired water.
        return ship ? CellState::Ship : CellState::Water;
    }
    if (!ship) {
        return CellState::Miss;
    }
    // Deriving sinking from complete segment coverage means earlier hits
    // change to Sunk automatically; no neighboring cells are touched.
    return isSunk(*ship) ? CellState::Sunk : CellState::Hit;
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
 * Reject invalid, duplicate and post-destruction shots before mutation.
 * Exactly one valid coordinate is marked. Geometry tells us whether it is
 * water or a ship, and coverage tells us whether the hit sinks that ship.
 */
ShotReport Board::receiveShot(Coordinate coordinate) noexcept
{
    if (!coordinate.isValid()) {
        return {ShotOutcome::InvalidCoordinate, std::nullopt};
    }
    if (!isFleetComplete()) {
        return {ShotOutcome::FleetIncomplete, std::nullopt};
    }
    if (allShipsSunk()) {
        return {ShotOutcome::FleetDestroyed, std::nullopt};
    }
    if (wasTargeted(coordinate)) {
        return {ShotOutcome::AlreadyTargeted, std::nullopt};
    }

    const Ship *ship = shipAt(coordinate);
    // Only convert to unsigned indices after validating both coordinates.
    shots_[static_cast<std::size_t>(coordinate.row)]
          [static_cast<std::size_t>(coordinate.column)] = true;

    if (!ship) {
        return {ShotOutcome::Miss, std::nullopt};
    }
    if (isSunk(*ship)) {
        // Copy only a fully discovered ship; ordinary hits hide its identity.
        return {ShotOutcome::Sunk, *ship};
    }
    return {ShotOutcome::Hit, std::nullopt};
}

/*
 * Centralize all shot-mark reads and reject invalid coordinates before
 * subscripting. This is also the repeat-shot check used during combat.
 */
bool Board::wasTargeted(Coordinate coordinate) const noexcept
{
    if (!coordinate.isValid()) {
        return false;
    }
    return shots_[static_cast<std::size_t>(coordinate.row)]
                 [static_cast<std::size_t>(coordinate.column)];
}

/*
 * Derive the number of incoming shots from the authoritative marks. No
 * independent mutable counter is needed in the board.
 */
std::size_t Board::shotCount() const noexcept
{
    std::size_t count = 0;
    for (const auto &row : shots_) {
        for (const bool marked : row) {
            if (marked) {
                ++count;
            }
        }
    }
    return count;
}

/*
 * Fixed ship geometry defines exactly which squares count toward sinking.
 * Touching ships have separate segment sets and cannot affect this result.
 */
bool Board::isSunk(const Ship &ship) const noexcept
{
    for (int segment = 0; segment < ship.length(); ++segment) {
        const auto position = ship.coordinateAt(segment);
        if (!position || !wasTargeted(*position)) {
            return false;
        }
    }
    return true;
}

/*
 * An absent or invalid identity is not a sunk ship. Reuse the single
 * coverage-based damage calculation for every positive query.
 */
bool Board::isShipSunk(ShipType type) const noexcept
{
    const Ship *ship = shipOfType(type);
    return ship != nullptr && isSunk(*ship);
}

/*
 * Remaining count is derived from the owned fleet and its segment marks.
 * It does not confuse an incomplete deployment with a defeated fleet.
 */
std::size_t Board::remainingShipCount() const noexcept
{
    std::size_t count = 0;
    for (const auto &ship : ships_) {
        if (ship && !isSunk(*ship)) {
            ++count;
        }
    }
    return count;
}

/*
 * Only a complete standard fleet can be defeated; an empty board is
 * never treated as a victory.
 */
bool Board::allShipsSunk() const noexcept
{
    return isFleetComplete() && remainingShipCount() == 0;
}

/*
 * Build a detached observation value. For unfired squares both hidden
 * geometry cases intentionally collapse to Unknown. Confirmed sunk ships
 * may be copied, but the identity of any merely hit ship is withheld.
 */
TargetingView Board::targetingView() const noexcept
{
    TargetingView view{};
    for (int row = 0; row < kBoardRows; ++row) {
        for (int column = 0; column < kBoardColumns; ++column) {
            auto &target = view.cells[static_cast<std::size_t>(row)]
                                     [static_cast<std::size_t>(column)];
            const auto state = *cellState({row, column});
            switch (state) {
            case CellState::Water:
            case CellState::Ship:
                target = TargetCellState::Unknown;
                break;
            case CellState::Miss:
                target = TargetCellState::Miss;
                break;
            case CellState::Hit:
                target = TargetCellState::Hit;
                break;
            case CellState::Sunk:
                target = TargetCellState::Sunk;
                break;
            }
        }
    }

    for (std::size_t slot = 0; slot < ships_.size(); ++slot) {
        if (ships_[slot] && isSunk(*ships_[slot])) {
            view.sunkShips[slot] = ships_[slot];
        }
    }
    return view;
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
 * Reset the canonical placement and shot state. All derived cell views,
 * damage and counts consequently become empty without additional work.
 */
void Board::clear() noexcept
{
    for (auto &ship : ships_) {
        ship.reset(); // Destroy the deployed value and release its slot.
    }
    shots_ = {}; // Value-initialize every incoming shot mark to false.
}

} // namespace battleships
