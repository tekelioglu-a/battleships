#include "gameengine.h"
#include "fleetdeployment.h"

namespace battleships {

/*
 * Explicitly validate the enum before indexing the owned boards. A cast
 * from an arbitrary integer must never be used directly as an array index.
 */
std::optional<std::size_t> GameEngine::sideIndex(PlayerSide side) noexcept
{
    switch (side) {
    case PlayerSide::Human:
        return 0U;
    case PlayerSide::Computer:
        return 1U;
    }
    return std::nullopt;
}

/*
 * Alternation has exactly two sides. Callers validate the input first;
 * this helper is not a public path for submitting an unvalidated side.
 */
PlayerSide GameEngine::opposite(PlayerSide side) noexcept
{
    return side == PlayerSide::Human ? PlayerSide::Computer : PlayerSide::Human;
}

/*
 * Return state by value, preventing callers from modifying the phase
 * without executing a permitted transition.
 */
GamePhase GameEngine::phase() const noexcept
{
    return phase_;
}

/*
 * Deployment and finished games have no actionable turn, even though
 * the engine stores a side internally for the active battle.
 */
std::optional<PlayerSide> GameEngine::currentTurn() const noexcept
{
    if (phase_ != GamePhase::Battle) {
        return std::nullopt;
    }
    return turn_;
}

/*
 * The winner is established during the final accepted shot, and cleared
 * only when the game is reset.
 */
std::optional<PlayerSide> GameEngine::winner() const noexcept
{
    return winner_;
}

/*
 * Check the same lifecycle boundary as placeShip before invoking the
 * board's existing non-mutating placement validation.
 */
PlacementResult GameEngine::canPlaceShip(PlayerSide side, ShipType type,
    Coordinate origin, Orientation orientation) const noexcept
{
    const auto slot = sideIndex(side);
    if (!slot) {
        return PlacementResult::InvalidPlayer;
    }
    if (phase_ != GamePhase::Deployment) {
        return PlacementResult::DeploymentClosed;
    }
    return boards_[*slot].canPlaceShip(type, origin, orientation);
}

/*
 * The board validates and commits geometry atomically; the engine owns
 * the phase gate and never permits changing ships during combat.
 */
PlacementResult GameEngine::placeShip(PlayerSide side, ShipType type,
    Coordinate origin, Orientation orientation) noexcept
{
    const auto slot = sideIndex(side);
    if (!slot) {
        return PlacementResult::InvalidPlayer;
    }
    if (phase_ != GamePhase::Deployment) {
        return PlacementResult::DeploymentClosed;
    }
    return boards_[*slot].placeShip(type, origin, orientation);
}

/*
 * Preview and commit use this single transaction construction path. On a
 * temporary board, the old instance of the selected identity is absent, so
 * overlapping its old position is permitted but other identities still block.
 */
PlacementResult GameEngine::preparePlacementEdit(PlayerSide side, ShipType type,
    Coordinate origin, Orientation orientation, Board &candidate) const noexcept
{
    const auto slot = sideIndex(side);
    if (!slot) {
        return PlacementResult::InvalidPlayer;
    }
    if (phase_ != GamePhase::Deployment) {
        return PlacementResult::DeploymentClosed;
    }

    candidate = boards_[*slot];
    if (candidate.shipOfType(type) && !candidate.removeShip(type)) {
        // Defensive: no shots should exist in a deployment-phase board.
        return PlacementResult::DeploymentClosed;
    }
    // Original Board placement validates type, orientation, bounds and overlap.
    return candidate.placeShip(type, origin, orientation);
}

PlacementResult GameEngine::canSetShipPlacement(PlayerSide side, ShipType type,
    Coordinate origin, Orientation orientation) const noexcept
{
    Board candidate;
    return preparePlacementEdit(side, type, origin, orientation, candidate);
}

PlacementResult GameEngine::setShipPlacement(PlayerSide side, ShipType type,
    Coordinate origin, Orientation orientation) noexcept
{
    Board candidate;
    const auto result = preparePlacementEdit(side, type, origin, orientation, candidate);
    if (result == PlacementResult::Success) {
        // Success implies a valid side and complete legal candidate; assign once.
        boards_[*sideIndex(side)] = candidate;
    }
    return result;
}

bool GameEngine::removeShip(PlayerSide side, ShipType type) noexcept
{
    const auto slot = sideIndex(side);
    return slot && phase_ == GamePhase::Deployment && boards_[*slot].removeShip(type);
}

bool GameEngine::autoDeployFleet(PlayerSide side, std::mt19937 &rng)
{
    const auto slot = sideIndex(side);
    if (!slot || phase_ != GamePhase::Deployment) {
        return false;
    }
    // Work on an independent board until all five ships are installed.
    const auto replacement = generateRandomFleet(rng);
    if (!replacement) {
        return false;
    }
    boards_[*slot] = *replacement;
    return true;
}

/*
 * Clearing one fleet is a deployment operation, not a way to erase
 * damage or reposition ships in an ongoing battle.
 */
bool GameEngine::clearFleet(PlayerSide side) noexcept
{
    const auto slot = sideIndex(side);
    if (!slot || phase_ != GamePhase::Deployment) {
        return false;
    }
    boards_[*slot].clear();
    return true;
}

/*
 * Both complete fleets are required. The first player and phase are
 * changed only after every prerequisite succeeds.
 */
StartResult GameEngine::startBattle() noexcept
{
    if (phase_ != GamePhase::Deployment) {
        return StartResult::NotInDeployment;
    }
    if (!boards_[0].isFleetComplete() || !boards_[1].isFleetComplete()) {
        return StartResult::IncompleteFleet;
    }
    turn_ = PlayerSide::Human;
    phase_ = GamePhase::Battle;
    return StartResult::Started;
}

/*
 * The engine treats a move as one transaction: validate actor, phase and
 * turn; delegate the single target mutation to Board; and only after an
 * accepted result record it and determine victory or the next turn.
 */
ShotReport GameEngine::fire(PlayerSide attacker, Coordinate target) noexcept
{
    const auto slot = sideIndex(attacker);
    if (!slot) {
        return {ShotOutcome::InvalidPlayer, std::nullopt};
    }
    if (phase_ != GamePhase::Battle) {
        return {ShotOutcome::BattleNotActive, std::nullopt};
    }
    if (attacker != turn_) {
        return {ShotOutcome::WrongTurn, std::nullopt};
    }

    // The defender is always the other board; no self-targeting is possible.
    Board &defender = boards_[std::size_t{1} - *slot];
    const ShotReport report = defender.receiveShot(target);
    if (!report.accepted()) {
        return report; // No log, winner or turn change on rejection.
    }

    // Each accepted move marks an unused square on one board. Hence at
    // most 200 marks exist across both boards; this fixed history can never
    // overflow. It needs neither dynamic allocation nor a second damage map.
    history_[historySize_] = ShotRecord{attacker, target, report};
    ++historySize_;

    if (defender.allShipsSunk()) {
        winner_ = attacker;
        phase_ = GamePhase::Finished; // No retaliation or extra turn.
    } else {
        turn_ = opposite(attacker); // Applies to misses, hits and sinkings.
    }
    return report;
}

/*
 * A trusted owner-facing view may be used by the controller at any time.
 * Const access means placement and firing still require engine operations.
 */
const Board *GameEngine::boardForOwner(PlayerSide side) const noexcept
{
    const auto slot = sideIndex(side);
    return slot ? &boards_[*slot] : nullptr;
}

/*
 * Direct an attacker toward a sanitized copy of the opposite board, not a
 * copy of the board object or its canonical geometry.
 */
std::optional<TargetingView> GameEngine::targetingView(PlayerSide attacker) const noexcept
{
    const auto slot = sideIndex(attacker);
    if (!slot) {
        return std::nullopt;
    }
    return boards_[std::size_t{1} - *slot].targetingView();
}

/*
 * A distinct, lifecycle-gated view implements the post-battle reveal.
 * During deployment and combat no final reveal exists.
 */
std::optional<Board::Grid> GameEngine::finalReveal(PlayerSide side) const noexcept
{
    const auto slot = sideIndex(side);
    if (!slot || phase_ != GamePhase::Finished) {
        return std::nullopt;
    }
    return boards_[*slot].cellStates();
}

/*
 * The count is the valid prefix length of the chronological accepted
 * history. Rejected attempts never increment it.
 */
std::size_t GameEngine::shotCount() const noexcept
{
    return historySize_;
}

/*
 * Bound the index by the valid prefix rather than only array capacity.
 * Return observations by value so the caller cannot mutate the log.
 */
std::optional<ShotRecord> GameEngine::historyAt(std::size_t index) const noexcept
{
    if (index >= historySize_) {
        return std::nullopt;
    }
    return history_[index];
}

/*
 * Reset all authoritative state as an explicit new-game operation. There
 * are no queued or asynchronous actions within this synchronous engine.
 */
void GameEngine::reset() noexcept
{
    for (auto &board : boards_) {
        board.clear();
    }
    history_ = {};
    historySize_ = 0;
    winner_.reset();
    turn_ = PlayerSide::Human;
    phase_ = GamePhase::Deployment;
}

} // namespace battleships
