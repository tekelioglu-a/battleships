#ifndef BATTLESHIPS_BOARD_H
#define BATTLESHIPS_BOARD_H

#include "ship.h"

#include <array>
#include <cstddef>
#include <optional>

namespace battleships {

/**
 * @brief One player's 10 x 10 board and standard fleet during deployment.
 *
 * The board owns up to five Ship values in a fixed-size array indexed by
 * their fleet identities. It derives cell occupancy directly from their
 * geometry, avoiding a second mutable occupancy matrix that could disagree
 * with the ship array. This is an engine-only object: no GUI, AI or turn
 * logic is present in Stage 3.
 */
class Board final
{
public:
    // A public value snapshot has ten rows, each with ten cell states.
    using Grid = std::array<std::array<CellState, kBoardColumns>, kBoardRows>;

    /**
     * @brief Construct a board with an empty fleet.
     *
     * Value-initialized optional slots contain no ships.
     */
    Board() noexcept = default;

    /**
     * @brief Check whether a ship can be placed without modifying the board.
     * @param type Candidate ship identity.
     * @param origin Candidate starting coordinate.
     * @param orientation Candidate direction.
     * @return Success or a specific PlacementResult explaining rejection.
     *
     * A failure is chosen in this order: invalid type, invalid orientation,
     * duplicate identity, out-of-bounds geometry, then overlap.
     */
    [[nodiscard]] PlacementResult canPlaceShip(
        ShipType type, Coordinate origin, Orientation orientation) const noexcept;

    /**
     * @brief Add one new ship to the board if all placement rules are met.
     * @param type Candidate ship identity.
     * @param origin Candidate starting coordinate.
     * @param orientation Candidate direction.
     * @return Success on insertion; otherwise the reason for rejection.
     *
     * The complete check occurs before mutation. Adjacent ships may touch,
     * but a ship must not overlap another or leave the board.
     */
    [[nodiscard]] PlacementResult placeShip(
        ShipType type, Coordinate origin, Orientation orientation) noexcept;

    /**
     * @brief Inspect the placement state of an individual square.
     * @param coordinate Square to inspect.
     * @return Water or Ship for a valid coordinate; std::nullopt if invalid.
     */
    [[nodiscard]] std::optional<CellState> cellState(Coordinate coordinate) const noexcept;

    /**
     * @brief Find the ship occupying a given square.
     * @param coordinate Square to inspect.
     * @return Read-only pointer to the owned ship, or nullptr for water/invalid input.
     *
     * The pointer is non-owning: it must not be retained across clear(),
     * assignment or destruction of the board.
     */
    [[nodiscard]] const Ship *shipAt(Coordinate coordinate) const noexcept;

    /**
     * @brief Find the deployed ship of a particular type.
     * @param type Ship identity to search for.
     * @return Read-only pointer, or nullptr if absent/invalid.
     *
     * The same non-owning pointer lifetime rules as shipAt() apply.
     */
    [[nodiscard]] const Ship *shipOfType(ShipType type) const noexcept;

    /**
     * @brief Produce a complete read-only-by-value view of board occupancy.
     * @return A 10 x 10 array indexed as [row][column].
     *
     * A caller may modify its returned copy without affecting the board.
     * This is an owner/debug view, not the restricted enemy targeting view;
     * the latter will be introduced with the game engine and AI.
     */
    [[nodiscard]] Grid cellStates() const noexcept;

    /**
     * @brief Count distinct ship types deployed on this board.
     * @return Number of deployed ships, from zero through kFleetShipCount.
     */
    [[nodiscard]] std::size_t deployedShipCount() const noexcept;

    /**
     * @brief Count squares occupied by legal, non-overlapping ships.
     * @return Number of occupied squares, from zero through kFleetOccupiedSquares.
     */
    [[nodiscard]] int occupiedSquareCount() const noexcept;

    /**
     * @brief Determine whether all five required ship types are present.
     * @return True once the complete legal standard fleet is deployed.
     */
    [[nodiscard]] bool isFleetComplete() const noexcept;

    /**
     * @brief Remove all ships, returning to an empty deployment board.
     *
     * Any previously borrowed Ship pointers become invalid. Battle lifecycle
     * and restrictions on when the board may be cleared belong to Stage 4.
     */
    void clear() noexcept;

private:
    // A checked placement includes the exact candidate and its validated
    // destination slot; nothing must be recalculated when committing it.
    struct PlacementCheck
    {
        PlacementResult result;
        std::optional<Ship> candidate;
        std::size_t slot = 0;
    };

    /**
     * @brief Shared validation for both preview and actual placement.
     * @param type Candidate ship identity.
     * @param origin Candidate starting coordinate.
     * @param orientation Candidate direction.
     * @return Failure result with no candidate, or success with a legal
     *         candidate and its destination fleet-array slot.
     */
    [[nodiscard]] PlacementCheck evaluatePlacement(
        ShipType type, Coordinate origin, Orientation orientation) const noexcept;

    // Each slot has only one allowable type. Optional expresses an undeployed
    // ship explicitly. Ship geometry is the sole mutable placement state.
    std::array<std::optional<Ship>, kFleetShipCount> ships_{};
};

} // namespace battleships

#endif // BATTLESHIPS_BOARD_H
