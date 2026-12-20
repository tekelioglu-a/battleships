#ifndef BATTLESHIPS_GAMEENGINE_H
#define BATTLESHIPS_GAMEENGINE_H

#include "board.h"

#include <array>
#include <cstddef>
#include <optional>
#include <random>

namespace battleships {

/**
 * @brief One accepted move in chronological order.
 *
 * The firing side, coordinate and sanitized outcome are public observations.
 * Ordinary hits carry no ship identity; sunk geometry is announced.
 */
struct ShotRecord
{
    PlayerSide attacker;
    Coordinate target;
    ShotReport report;
};

/**
 * @brief Authoritative, Qt-independent lifecycle and turn manager.
 *
 * Owns both boards, grants placement only during deployment, requires two
 * complete fleets before battle and applies only the current player's
 * valid shot against the opposite board. It owns no GUI, timer or AI.
 *
 * Owner-facing board access is read-only and intended for the trusted game
 * controller. Future strategies must receive the detached TargetingView,
 * never the full GameEngine or a raw enemy Board.
 */
class GameEngine final
{
public:
    // Each player can target each of the opponent's 100 squares at most once.
    // The fixed upper bound avoids allocating or losing history after a shot.
    static constexpr std::size_t kHistoryCapacity =
        2U * static_cast<std::size_t>(kBoardRows)
           * static_cast<std::size_t>(kBoardColumns);

    /**
     * @brief Construct an empty game in the deployment phase.
     *
     * Both value-initialized boards and the shot history begin empty.
     */
    GameEngine() noexcept = default;

    /**
     * @brief Read the current game lifecycle phase.
     * @return Deployment, Battle or Finished.
     */
    [[nodiscard]] GamePhase phase() const noexcept;

    /**
     * @brief Read the side permitted to fire now.
     * @return Current side during battle; nullopt otherwise.
     */
    [[nodiscard]] std::optional<PlayerSide> currentTurn() const noexcept;

    /**
     * @brief Read the winning side after the final sinking.
     * @return Human, Computer or nullopt before a victory.
     */
    [[nodiscard]] std::optional<PlayerSide> winner() const noexcept;

    /**
     * @brief Validate a proposed placement on the specified owner's board.
     * @param side Fleet owner.
     * @param type Candidate identity.
     * @param origin Proposed first coordinate.
     * @param orientation Proposed direction.
     * @return Exact rejection or Success without modifying either board.
     */
    [[nodiscard]] PlacementResult canPlaceShip(PlayerSide side, ShipType type,
        Coordinate origin, Orientation orientation) const noexcept;

    /**
     * @brief Place one ship only while the game is in deployment.
     * @param side Fleet owner.
     * @param type Candidate identity.
     * @param origin Proposed first coordinate.
     * @param orientation Proposed direction.
     * @return Exact placement result; rejection leaves the game unchanged.
     */
    [[nodiscard]] PlacementResult placeShip(PlayerSide side, ShipType type,
        Coordinate origin, Orientation orientation) noexcept;

    /**
     * @brief Preview placing a new ship or repositioning the same identity.
     * @param side Fleet owner.
     * @param type Ship identity (may already be deployed).
     * @param origin Proposed first square.
     * @param orientation Proposed horizontal or vertical direction.
     * @return PlacementResult from the same validation used for the commit.
     *
     * An existing ship is removed from a temporary copy only, so a preview can
     * overlap its old squares without mutating the real fleet.
     */
    [[nodiscard]] PlacementResult canSetShipPlacement(PlayerSide side, ShipType type,
        Coordinate origin, Orientation orientation) const noexcept;

    /**
     * @brief Atomically place or reposition one ship during deployment.
     * @param side Fleet owner.
     * @param type Ship identity.
     * @param origin Proposed first square.
     * @param orientation Proposed direction.
     * @return Success or exact rejection; failed edits preserve old geometry.
     *
     * The original placeShip method still prohibits duplicate identities.
     */
    [[nodiscard]] PlacementResult setShipPlacement(PlayerSide side, ShipType type,
        Coordinate origin, Orientation orientation) noexcept;

    /**
     * @brief Return one ship to the undeployed fleet during deployment.
     * @param side Fleet owner.
     * @param type Identity to remove.
     * @return True for a removed ship, false on invalid input or phase.
     */
    [[nodiscard]] bool removeShip(PlayerSide side, ShipType type) noexcept;

    /**
     * @brief Replace a fleet with a complete legal randomized arrangement.
     * @param side Fleet owner.
     * @param rng Caller-owned seeded random number generator.
     * @return True on complete installation; false on invalid phase/side or
     *         generator failure, preserving the previous fleet.
     */
    [[nodiscard]] bool autoDeployFleet(PlayerSide side, std::mt19937 &rng);

    /**
     * @brief Clear one owner's incomplete or completed deployment.
     * @param side Fleet owner.
     * @return True if cleared during deployment; false for other phases or
     *         an invalid side, without changing the game.
     */
    [[nodiscard]] bool clearFleet(PlayerSide side) noexcept;

    /**
     * @brief Start combat after both complete legal fleets are present.
     * @return Started, IncompleteFleet or NotInDeployment.
     *
     * A successful start always grants the first turn to the human.
     */
    [[nodiscard]] StartResult startBattle() noexcept;

    /**
     * @brief Submit one shot for the specified attacker.
     * @param attacker Side requesting the move.
     * @param target Coordinate on the opposing board.
     * @return Sanitized rejection, Miss, Hit or Sunk.
     *
     * Reject invalid side, phase or turn before touching the board; then
     * reuse Board::receiveShot for coordinate, repeat and combat validation.
     * Every accepted shot is logged. A winning shot ends the game immediately;
     * otherwise the turn passes to the other side, regardless of outcome.
     */
    [[nodiscard]] ShotReport fire(PlayerSide attacker, Coordinate target) noexcept;

    /**
     * @brief Obtain a trusted controller's read-only owner-facing board.
     * @param side Owner of the full board.
     * @return Pointer to the owned board, or nullptr for an invalid side.
     *
     * Do not expose the opponent board or the engine itself to a strategy.
     * The board is non-owning, tied to this GameEngine's lifetime.
     */
    [[nodiscard]] const Board *boardForOwner(PlayerSide side) const noexcept;

    /**
     * @brief Obtain the information a specified attacker is allowed to see.
     * @param attacker Attacking side, whose opponent is observed.
     * @return Detached sanitized observation or nullopt for an invalid side.
     *
     * Even after victory this remains a shot-only view; use finalReveal
     * for the explicit post-battle display of undiscovered positions.
     */
    [[nodiscard]] std::optional<TargetingView> targetingView(
        PlayerSide attacker) const noexcept;

    /**
     * @brief Reveal a full owner-facing grid only after the game has ended.
     * @param side Owner of the board being revealed.
     * @return Full grid snapshot if Finished and side valid; nullopt otherwise.
     */
    [[nodiscard]] std::optional<Board::Grid> finalReveal(PlayerSide side) const noexcept;

    /**
     * @brief Count accepted game moves in chronological history.
     * @return Number of stored records, excluding every rejected attempt.
     */
    [[nodiscard]] std::size_t shotCount() const noexcept;

    /**
     * @brief Return a detached chronological shot record.
     * @param index Zero-based accepted move index.
     * @return Copy of the record or nullopt if outside the recorded history.
     */
    [[nodiscard]] std::optional<ShotRecord> historyAt(std::size_t index) const noexcept;

    /**
     * @brief Reset both fleets, incoming shots, history, turn and winner.
     *
     * Explicitly discards the current game. A future GUI must obtain any
     * necessary confirmation before calling this operation.
     */
    void reset() noexcept;

private:
    /**
     * @brief Validate a side and map it to one of the two board slots.
     * @param side Requested owner or attacker.
     * @return Index 0 (human), 1 (computer), or nullopt if invalid.
     */
    [[nodiscard]] static std::optional<std::size_t> sideIndex(PlayerSide side) noexcept;

    /**
     * @brief Construct the exact candidate board shared by preview and commit.
     * @param side Fleet owner.
     * @param type Ship identity.
     * @param origin Proposed first square.
     * @param orientation Proposed direction.
     * @param candidate Output copy of the proposed board on success.
     * @return The validation result; never changes the authoritative game.
     */
    [[nodiscard]] PlacementResult preparePlacementEdit(PlayerSide side, ShipType type,
        Coordinate origin, Orientation orientation, Board &candidate) const noexcept;

    /**
     * @brief Select the opposite of an already-validated side.
     * @param side Valid current attacker.
     * @return Opposite side, used only after sideIndex has succeeded.
     */
    [[nodiscard]] static PlayerSide opposite(PlayerSide side) noexcept;

    // No writable Board references leave the engine.
    std::array<Board, 2> boards_{};
    GamePhase phase_ = GamePhase::Deployment;
    PlayerSide turn_ = PlayerSide::Human;
    std::optional<PlayerSide> winner_{};

    // Bounded public-observation history, separate from authoritative board
    // geometry. Its cursor counts the contiguous prefix of accepted moves.
    std::array<std::optional<ShotRecord>, kHistoryCapacity> history_{};
    std::size_t historySize_ = 0;
};

} // namespace battleships

#endif // BATTLESHIPS_GAMEENGINE_H
