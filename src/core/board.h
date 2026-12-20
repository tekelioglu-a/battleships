#ifndef BATTLESHIPS_BOARD_H
#define BATTLESHIPS_BOARD_H

#include "ship.h"

#include <array>
#include <cstddef>
#include <optional>

namespace battleships {

/**
 * @brief Result returned for one attempted shot.
 *
 * Only a sinking event carries ship geometry (known identity, length and
 * occupied coordinates). A normal hit never discloses the ship identity.
 */
struct ShotReport
{
    ShotOutcome outcome;
    std::optional<Ship> sunkShip;

    /**
     * @brief Determine whether this was a valid, applied shot.
     * @return True only for Miss, Hit or Sunk.
     */
    [[nodiscard]] constexpr bool accepted() const noexcept
    {
        return outcome == ShotOutcome::Miss || outcome == ShotOutcome::Hit
            || outcome == ShotOutcome::Sunk;
    }
};

/**
 * @brief Copyable attack observations safe to give to a future AI strategy.
 *
 * The default grid is entirely Unknown. Only sunk ship geometry is shared;
 * no references to the opponent's Board or to undiscovered ships are stored.
 */
struct TargetingView
{
    using Grid = std::array<std::array<TargetCellState, kBoardColumns>, kBoardRows>;
    Grid cells{};
    std::array<std::optional<Ship>, kFleetShipCount> sunkShips{};
};

/**
 * @brief One player's 10 x 10 board, standard fleet and incoming shots.
 *
 * The board owns up to five Ship values in a fixed-size array indexed by
 * their fleet identities. It derives cell occupancy directly from their
 * geometry, avoiding a second mutable occupancy matrix that could disagree
 * with the ship array. A separate boolean grid records only whether a shot
 * was fired. Damage and sinking are derived, never stored as duplicated state.
 * Board applies local rules; GameEngine controls the lifecycle and turns.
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
     * @brief Remove one deployed identity before any shots have been received.
     * @param type Ship to remove.
     * @return True if a deployed ship was removed; false for an absent/invalid
     *         identity or when there are existing shot marks.
     *
     * GameEngine additionally enforces its deployment phase. The board's
     * standalone protection prevents editing geometry after receiving fire.
     * Borrowed pointers to the removed ship cease to be valid.
     */
    [[nodiscard]] bool removeShip(ShipType type) noexcept;

    /**
     * @brief Inspect the owner-facing placement and combat state of a square.
     * @param coordinate Square to inspect.
     * @return Water, Ship, Miss, Hit or Sunk; std::nullopt if invalid.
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
     * @brief Produce a complete read-only-by-value view of placement and combat state.
     * @return A 10 x 10 array indexed as [row][column].
     *
     * A caller may modify its returned copy without affecting the board.
     * This is an owner/debug view; attackers must receive targetingView() instead.
     */
    [[nodiscard]] Grid cellStates() const noexcept;

    /**
     * @brief Apply one incoming shot to this complete, surviving fleet.
     * @param coordinate Target square.
     * @return Rejection or Miss, Hit or Sunk (with known sunk geometry).
     *
     * Invalid, repeated, incomplete-fleet and post-destruction shots do not
     * mutate the board. Turn/lifecycle validation belongs to GameEngine.
     */
    [[nodiscard]] ShotReport receiveShot(Coordinate coordinate) noexcept;

    /**
     * @brief Determine whether a valid square has already been targeted.
     * @param coordinate Square to check.
     * @return True only for a valid, previously fired-at square.
     */
    [[nodiscard]] bool wasTargeted(Coordinate coordinate) const noexcept;

    /**
     * @brief Count all accepted incoming shots.
     * @return Number of marked squares, with no duplicated mutable counter.
     */
    [[nodiscard]] std::size_t shotCount() const noexcept;

    /**
     * @brief Derive the damage status of one deployed ship from shot marks.
     * @param type Ship identity to check.
     * @return True only if an existing ship's every square was targeted.
     */
    [[nodiscard]] bool isShipSunk(ShipType type) const noexcept;

    /**
     * @brief Count placed ships not yet sunk.
     * @return Number of surviving deployed ships.
     */
    [[nodiscard]] std::size_t remainingShipCount() const noexcept;

    /**
     * @brief Detect destruction of a complete standard fleet.
     * @return True only if all five deployed ships have sunk.
     */
    [[nodiscard]] bool allShipsSunk() const noexcept;

    /**
     * @brief Produce a sanitized, read-only-by-value view for an attacker.
     * @return Unknown/Miss/Hit/Sunk grid and only confirmed sunk ships.
     *
     * Unfired water and undiscovered ships are indistinguishable. The
     * snapshot keeps no pointer or reference to the underlying board.
     */
    [[nodiscard]] TargetingView targetingView() const noexcept;

    /**
     * @brief Count distinct ship types deployed on this board.
     * @return Number of deployed ships, from zero through kFleetShipCount.
     */
    [[nodiscard]] std::size_t deployedShipCount() const noexcept;

    /**
     * @brief Count squares occupied by legal ships, including sunk ships.
     * @return Number of occupied squares, from zero through kFleetOccupiedSquares.
     */
    [[nodiscard]] int occupiedSquareCount() const noexcept;

    /**
     * @brief Determine whether all five required ship types are present.
     * @return True once the complete legal standard fleet is deployed.
     */
    [[nodiscard]] bool isFleetComplete() const noexcept;

    /**
     * @brief Remove all ships and shot marks, returning to an empty deployment board.
     *
     * Any previously borrowed Ship pointers become invalid. Battle lifecycle
     * and restrictions on clearing an active game are enforced by GameEngine.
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

    /**
     * @brief Check a known deployed ship's complete segment coverage.
     * @param ship Immutable, valid geometry owned by this board.
     * @return True if every occupied coordinate has a shot mark.
     */
    [[nodiscard]] bool isSunk(const Ship &ship) const noexcept;

    // Each slot has only one allowable type. Optional expresses an undeployed
    // ship explicitly. Ship geometry is the sole mutable placement state.
    std::array<std::optional<Ship>, kFleetShipCount> ships_{};

    // Marks encode only accepted shots, not hit/miss, ship type or damage.
    // Those are derived from ship geometry. Value initialization clears all.
    std::array<std::array<bool, kBoardColumns>, kBoardRows> shots_{};
};

} // namespace battleships

#endif // BATTLESHIPS_BOARD_H
