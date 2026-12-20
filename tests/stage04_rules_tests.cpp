#include "test_fixtures.h"

#include <array>
#include <iostream>
#include <limits>
#include <random>

namespace {

using namespace battleships;
using namespace battleships::tests;

/**
 * @brief Exercise Board combat, repeat rejection, masking and sinking.
 *
 * Verify that only real shots change marks, that adjacent ships remain
 * undamaged, and that a defeated or incomplete board rejects more shots.
 */
void testBoardCombat()
{
    Board board;
    CHECK(!board.allShipsSunk());
    CHECK(board.remainingShipCount() == 0);
    CHECK(board.receiveShot({0, 0}).outcome == ShotOutcome::FleetIncomplete);
    CHECK(board.receiveShot({-1, 0}).outcome == ShotOutcome::InvalidCoordinate);
    CHECK(board.shotCount() == 0);
    deploy(board, fleetA);

    CHECK(board.remainingShipCount() == 5);
    CHECK(board.cellState({0, 0}) == CellState::Ship);
    CHECK(board.cellState({4, 4}) == CellState::Water);
    const auto original = board.targetingView();
    CHECK(original.cells[0][0] == TargetCellState::Unknown);
    CHECK(original.cells[4][4] == TargetCellState::Unknown);
    for (const auto &ship : original.sunkShips) {
        CHECK(!ship);
    }

    const auto miss = board.receiveShot({4, 4});
    CHECK(miss.accepted());
    CHECK(miss.outcome == ShotOutcome::Miss);
    CHECK(!miss.sunkShip);
    CHECK(board.cellState({4, 4}) == CellState::Miss);
    CHECK(board.receiveShot({4, 4}).outcome == ShotOutcome::AlreadyTargeted);
    CHECK(board.shotCount() == 1);
    CHECK(!board.wasTargeted({std::numeric_limits<int>::min(), 0}));
    CHECK(board.receiveShot({0, std::numeric_limits<int>::max()}).outcome
          == ShotOutcome::InvalidCoordinate);

    for (int column = 0; column < 5; ++column) {
        const auto shot = board.receiveShot({0, column});
        CHECK(shot.accepted());
        if (column < 4) {
            CHECK(shot.outcome == ShotOutcome::Hit);
            CHECK(!shot.sunkShip);
            CHECK(!board.isShipSunk(ShipType::AircraftCarrier));
            CHECK(board.cellState({0, column}) == CellState::Hit);
            CHECK(board.receiveShot({0, column}).outcome == ShotOutcome::AlreadyTargeted);
        } else {
            verifySunk(shot, fleetA[0]);
        }
    }

    CHECK(board.remainingShipCount() == 4);
    CHECK(board.isShipSunk(ShipType::AircraftCarrier));
    CHECK(!board.isShipSunk(static_cast<ShipType>(999)));
    CHECK(!board.isShipSunk(ShipType::Battleship));
    CHECK(board.shotCount() == 6);
    CHECK(board.receiveShot({0, 0}).outcome == ShotOutcome::AlreadyTargeted);
    CHECK(board.cellState({0, 5}) == CellState::Ship); // End-touching battleship.
    CHECK(board.cellState({1, 0}) == CellState::Ship); // Side-touching cruiser.
    CHECK(board.cellState({1, 4}) == CellState::Water); // Water next to sunk ship.
    CHECK(!board.wasTargeted({0, 5}));
    CHECK(!board.wasTargeted({1, 4}));

    const auto revealed = board.targetingView();
    for (std::size_t column = 0; column < 5; ++column) {
        CHECK(revealed.cells[0][column] == TargetCellState::Sunk);
    }
    CHECK(revealed.cells[0][5] == TargetCellState::Unknown);
    CHECK(revealed.cells[1][0] == TargetCellState::Unknown);
    CHECK(revealed.cells[1][4] == TargetCellState::Unknown);
    CHECK(revealed.cells[4][4] == TargetCellState::Miss);
    CHECK(revealed.sunkShips[0].has_value());
    for (std::size_t i = 1; i < revealed.sunkShips.size(); ++i) {
        CHECK(!revealed.sunkShips[i]);
    }

    // A value copy of a damaged board preserves damage without sharing marks.
    Board copy = board;
    CHECK(copy.cellStates() == board.cellStates());
    CHECK(copy.shotCount() == 6);
    copy.clear();
    CHECK(copy.shotCount() == 0);
    CHECK(!copy.allShipsSunk());
    CHECK(board.shotCount() == 6);

    // Finish the remaining 12 occupied squares, leaving adjacent water alone.
    for (const auto position : orderedTargets(fleetA, false)) {
        if (expectedShip(fleetA, position) && !board.wasTargeted(position)) {
            CHECK(board.receiveShot(position).accepted());
        }
    }
    CHECK(board.allShipsSunk());
    CHECK(board.remainingShipCount() == 0);
    CHECK(board.shotCount() == 18); // All 17 hits and the original miss.
    CHECK(board.receiveShot({9, 0}).outcome == ShotOutcome::FleetDestroyed);
    CHECK(board.shotCount() == 18);
    board.clear();
    CHECK(board.shotCount() == 0);
    CHECK(board.deployedShipCount() == 0);
    CHECK(!board.allShipsSunk());
    CHECK(board.cellState({0, 0}) == CellState::Water);
}

/**
 * @brief Validate phase transitions, placement gates and deployment reset.
 *
 * Both complete fleets are mandatory; coordinate and overlap checks remain
 * the Stage 3 implementation. No mutable board can bypass GameEngine.
 */
void testDeploymentAndStart()
{
    GameEngine game;
    const auto badSide = static_cast<PlayerSide>(999);
    CHECK(game.phase() == GamePhase::Deployment);
    CHECK(!game.currentTurn());
    CHECK(!game.winner());
    CHECK(!game.finalReveal(PlayerSide::Human));
    CHECK(!game.targetingView(badSide));
    CHECK(game.boardForOwner(badSide) == nullptr);
    CHECK(game.startBattle() == StartResult::IncompleteFleet);
    CHECK(game.fire(PlayerSide::Human, {0, 0}).outcome == ShotOutcome::BattleNotActive);
    CHECK(game.fire(badSide, {0, 0}).outcome == ShotOutcome::InvalidPlayer);
    CHECK(game.placeShip(badSide, ShipType::Destroyer, {0, 0}, Orientation::Vertical)
          == PlacementResult::InvalidPlayer);
    CHECK(game.canPlaceShip(badSide, ShipType::Destroyer, {0, 0}, Orientation::Vertical)
          == PlacementResult::InvalidPlayer);
    CHECK(!game.clearFleet(badSide));
    CHECK(game.canPlaceShip(PlayerSide::Human, ShipType::AircraftCarrier,
                           {0, 0}, Orientation::Horizontal) == PlacementResult::Success);
    CHECK(game.boardForOwner(PlayerSide::Human)->deployedShipCount() == 0);
    CHECK(game.placeShip(PlayerSide::Human, ShipType::Destroyer,
                         {9, 9}, Orientation::Vertical) == PlacementResult::OutOfBounds);

    CHECK(game.placeShip(PlayerSide::Human, ShipType::AircraftCarrier,
                         {0, 0}, Orientation::Horizontal) == PlacementResult::Success);
    CHECK(game.placeShip(PlayerSide::Human, ShipType::Cruiser,
                         {0, 2}, Orientation::Vertical) == PlacementResult::Overlap);
    CHECK(game.clearFleet(PlayerSide::Human));
    CHECK(game.boardForOwner(PlayerSide::Human)->deployedShipCount() == 0);

    deploy(game, PlayerSide::Human, fleetA);
    CHECK(game.startBattle() == StartResult::IncompleteFleet);
    deploy(game, PlayerSide::Computer, fleetB);
    CHECK(game.startBattle() == StartResult::Started);
    CHECK(game.phase() == GamePhase::Battle);
    CHECK(game.currentTurn() == PlayerSide::Human);
    CHECK(game.startBattle() == StartResult::NotInDeployment);
    CHECK(!game.clearFleet(PlayerSide::Human));
    CHECK(game.canPlaceShip(PlayerSide::Human, ShipType::Cruiser,
                           {0, 2}, Orientation::Vertical) == PlacementResult::DeploymentClosed);
    CHECK(game.placeShip(PlayerSide::Computer, ShipType::Destroyer,
                         {0, 0}, Orientation::Vertical) == PlacementResult::DeploymentClosed);
    CHECK(game.boardForOwner(PlayerSide::Human)->isFleetComplete());
    CHECK(game.boardForOwner(PlayerSide::Computer)->isFleetComplete());
    CHECK(!game.finalReveal(PlayerSide::Computer));
    CHECK(!game.historyAt(0));
}

/**
 * @brief Verify rejection without consuming a turn or altering either board.
 *
 * Exercise missed shots, ordinary hits, repeated water/hit coordinates,
 * invalid actors and extreme coordinates; verify accepted history ordering.
 */
void testTurnRejectionsAndHistory()
{
    GameEngine game;
    deploy(game, PlayerSide::Human, fleetA);
    deploy(game, PlayerSide::Computer, fleetB);
    REQUIRE(game.startBattle() == StartResult::Started);

    const auto initialHuman = game.boardForOwner(PlayerSide::Human)->cellStates();
    const auto initialComputer = game.boardForOwner(PlayerSide::Computer)->cellStates();
    CHECK(game.fire(PlayerSide::Computer, {0, 0}).outcome == ShotOutcome::WrongTurn);
    CHECK(game.fire(PlayerSide::Human, {-1, 0}).outcome == ShotOutcome::InvalidCoordinate);
    CHECK(game.fire(PlayerSide::Human, {0, 10}).outcome == ShotOutcome::InvalidCoordinate);
    CHECK(game.shotCount() == 0);
    CHECK(game.currentTurn() == PlayerSide::Human);
    CHECK(game.boardForOwner(PlayerSide::Human)->cellStates() == initialHuman);
    CHECK(game.boardForOwner(PlayerSide::Computer)->cellStates() == initialComputer);

    CHECK(game.fire(PlayerSide::Human, {4, 4}).outcome == ShotOutcome::Miss);
    CHECK(game.currentTurn() == PlayerSide::Computer);
    CHECK(game.fire(PlayerSide::Human, {0, 0}).outcome == ShotOutcome::WrongTurn);
    CHECK(game.fire(PlayerSide::Computer, {0, 0}).outcome == ShotOutcome::Hit);
    CHECK(game.currentTurn() == PlayerSide::Human);

    const auto humanBefore = game.boardForOwner(PlayerSide::Human)->cellStates();
    const auto computerBefore = game.boardForOwner(PlayerSide::Computer)->cellStates();
    CHECK(game.fire(PlayerSide::Human, {4, 4}).outcome == ShotOutcome::AlreadyTargeted);
    CHECK(game.shotCount() == 2);
    CHECK(game.currentTurn() == PlayerSide::Human);
    CHECK(game.boardForOwner(PlayerSide::Human)->cellStates() == humanBefore);
    CHECK(game.boardForOwner(PlayerSide::Computer)->cellStates() == computerBefore);
    CHECK(game.fire(PlayerSide::Human, {0, 9}).outcome == ShotOutcome::Hit);
    CHECK(game.fire(PlayerSide::Computer, {0, 0}).outcome == ShotOutcome::AlreadyTargeted);
    CHECK(game.currentTurn() == PlayerSide::Computer);
    CHECK(game.fire(PlayerSide::Computer, {4, 4}).outcome == ShotOutcome::Miss);
    CHECK(game.shotCount() == 4);

    constexpr std::array<Coordinate, 4> expectedCoords{{{4, 4}, {0, 0}, {0, 9}, {4, 4}}};
    constexpr std::array<ShotOutcome, 4> expectedOutcomes{{
        ShotOutcome::Miss, ShotOutcome::Hit, ShotOutcome::Hit, ShotOutcome::Miss
    }};
    for (std::size_t i = 0; i < expectedCoords.size(); ++i) {
        const auto record = game.historyAt(i);
        REQUIRE(record.has_value());
        CHECK(record->attacker == (i % 2 == 0 ? PlayerSide::Human : PlayerSide::Computer));
        CHECK(record->target == expectedCoords[i]);
        CHECK(record->report.outcome == expectedOutcomes[i]);
        CHECK(!record->report.sunkShip);
    }
    CHECK(!game.historyAt(4));
    CHECK(!game.historyAt(std::numeric_limits<std::size_t>::max()));
    CHECK(game.boardForOwner(PlayerSide::Human)->shotCount() == 2);
    CHECK(game.boardForOwner(PlayerSide::Computer)->shotCount() == 2);
    CHECK(!game.winner());

    // Sink a ship without winning, then reject a repeat on a SUNK square.
    CHECK(game.fire(PlayerSide::Human, {8, 8}).outcome == ShotOutcome::Hit);
    CHECK(game.fire(PlayerSide::Computer, {4, 5}).outcome == ShotOutcome::Miss);
    verifySunk(game.fire(PlayerSide::Human, {9, 8}), fleetB[4]);
    CHECK(game.currentTurn() == PlayerSide::Computer);
    const auto sinkRecord = game.historyAt(6);
    REQUIRE(sinkRecord);
    verifySunk(sinkRecord->report, fleetB[4]);
    CHECK(sinkRecord->target == Coordinate{9, 8});
    CHECK(game.fire(PlayerSide::Computer, {4, 6}).outcome == ShotOutcome::Miss);
    CHECK(game.fire(PlayerSide::Human, {8, 8}).outcome == ShotOutcome::AlreadyTargeted);
    CHECK(game.currentTurn() == PlayerSide::Human);
    CHECK(game.shotCount() == 8);
    const auto targetView = game.targetingView(PlayerSide::Human);
    REQUIRE(targetView);
    CHECK(targetView->cells[8][8] == TargetCellState::Sunk);
    CHECK(targetView->cells[9][8] == TargetCellState::Sunk);
    CHECK(targetView->cells[8][9] == TargetCellState::Unknown);

    // Reset an unfinished game explicitly; stale history and damage vanish.
    game.reset();
    CHECK(game.phase() == GamePhase::Deployment);
    CHECK(game.shotCount() == 0 && !game.historyAt(0));
    CHECK(!game.currentTurn() && !game.winner());
    CHECK(game.boardForOwner(PlayerSide::Human)->shotCount() == 0);
    CHECK(game.boardForOwner(PlayerSide::Computer)->shotCount() == 0);
    CHECK(game.boardForOwner(PlayerSide::Human)->deployedShipCount() == 0);
}

/**
 * @brief Prove two distinct hidden fleets with identical observations yield
 *        identical restricted views and no hit identity disclosure.
 */
void testHiddenInformation()
{
    GameEngine first;
    GameEngine second;
    deploy(first, PlayerSide::Human, fleetA);
    deploy(first, PlayerSide::Computer, fleetA);
    deploy(second, PlayerSide::Human, fleetA);
    deploy(second, PlayerSide::Computer, fleetB);
    REQUIRE(first.startBattle() == StartResult::Started);
    REQUIRE(second.startBattle() == StartResult::Started);

    CHECK(first.boardForOwner(PlayerSide::Computer)->cellStates()
          != second.boardForOwner(PlayerSide::Computer)->cellStates());
    const auto initialA = first.targetingView(PlayerSide::Human);
    const auto initialB = second.targetingView(PlayerSide::Human);
    REQUIRE(initialA && initialB);
    CHECK(initialA->cells == initialB->cells);

    // A1 occupied by different ship identities in the two fixtures.
    const auto shotA = first.fire(PlayerSide::Human, {0, 0});
    const auto shotB = second.fire(PlayerSide::Human, {0, 0});
    CHECK(shotA.outcome == ShotOutcome::Hit && shotB.outcome == ShotOutcome::Hit);
    CHECK(!shotA.sunkShip && !shotB.sunkShip);
    const auto viewA = first.targetingView(PlayerSide::Human);
    const auto viewB = second.targetingView(PlayerSide::Human);
    REQUIRE(viewA && viewB);
    CHECK(viewA->cells == viewB->cells);
    for (std::size_t i = 0; i < kFleetShipCount; ++i) {
        CHECK(!viewA->sunkShips[i] && !viewB->sunkShips[i]);
    }
    CHECK(!first.finalReveal(PlayerSide::Computer));
    CHECK(!second.finalReveal(PlayerSide::Computer));
}

/**
 * @brief Exercise the maximum-length legal battle and a computer victory.
 *
 * Both sides fire at all water first in the longest battle, then all ship
 * squares. Human wins on move 199; one square of the human's final surviving ship remains unhit
 * and must be visible through the explicit final reveal, not the attacker view.
 */
void testVictoryAndReset()
{
    GameEngine game;
    deploy(game, PlayerSide::Human, fleetA);
    deploy(game, PlayerSide::Computer, fleetB);
    REQUIRE(game.startBattle() == StartResult::Started);
    const auto humanTargets = orderedTargets(fleetB, true);
    const auto computerTargets = orderedTargets(fleetA, true);

    for (std::size_t i = 0; i < humanTargets.size(); ++i) {
        CHECK(game.currentTurn() == PlayerSide::Human);
        CHECK(game.fire(PlayerSide::Human, humanTargets[i]).accepted());
        if (i + 1 == humanTargets.size()) {
            break;
        }
        CHECK(game.phase() == GamePhase::Battle);
        CHECK(game.currentTurn() == PlayerSide::Computer);
        CHECK(game.fire(PlayerSide::Computer, computerTargets[i]).accepted());
        CHECK(game.phase() == GamePhase::Battle);
    }

    CHECK(game.phase() == GamePhase::Finished);
    CHECK(game.winner() == PlayerSide::Human);
    CHECK(!game.currentTurn());
    CHECK(game.shotCount() == 199);
    CHECK(game.boardForOwner(PlayerSide::Computer)->allShipsSunk());
    CHECK(game.boardForOwner(PlayerSide::Human)->remainingShipCount() == 1);
    CHECK(game.boardForOwner(PlayerSide::Computer)->shotCount() == 100);
    CHECK(game.boardForOwner(PlayerSide::Human)->shotCount() == 99);
    const auto last = game.historyAt(198);
    REQUIRE(last);
    CHECK(last->attacker == PlayerSide::Human);
    CHECK(last->report.outcome == ShotOutcome::Sunk);
    CHECK(!game.historyAt(199));

    const auto reveal = game.finalReveal(PlayerSide::Human);
    const auto masked = game.targetingView(PlayerSide::Computer);
    REQUIRE(reveal && masked);
    const Coordinate untouched = computerTargets.back();
    CHECK((*reveal)[static_cast<std::size_t>(untouched.row)]
                   [static_cast<std::size_t>(untouched.column)] == CellState::Ship);
    CHECK(masked->cells[static_cast<std::size_t>(untouched.row)]
                       [static_cast<std::size_t>(untouched.column)] == TargetCellState::Unknown);
    CHECK(game.finalReveal(PlayerSide::Computer).has_value());

    // Reject any retaliation, placement, or attempted restart after victory.
    CHECK(game.fire(PlayerSide::Computer, untouched).outcome == ShotOutcome::BattleNotActive);
    CHECK(game.fire(PlayerSide::Human, {0, 0}).outcome == ShotOutcome::BattleNotActive);
    CHECK(game.startBattle() == StartResult::NotInDeployment);
    CHECK(!game.clearFleet(PlayerSide::Human));
    CHECK(game.shotCount() == 199);
    CHECK(game.winner() == PlayerSide::Human);

    game.reset();
    CHECK(game.phase() == GamePhase::Deployment);
    CHECK(!game.winner() && !game.currentTurn());
    CHECK(game.shotCount() == 0 && !game.historyAt(0));
    CHECK(!game.finalReveal(PlayerSide::Human));
    CHECK(game.boardForOwner(PlayerSide::Human)->deployedShipCount() == 0);
    CHECK(game.boardForOwner(PlayerSide::Computer)->shotCount() == 0);
    CHECK(game.startBattle() == StartResult::IncompleteFleet);

    // The computer can win by the same rules; no AI is used in the test.
    deploy(game, PlayerSide::Human, fleetA);
    deploy(game, PlayerSide::Computer, fleetB);
    REQUIRE(game.startBattle() == StartResult::Started);
    const auto computerHits = orderedTargets(fleetA, false);
    const auto humanMisses = orderedTargets(fleetB, true);
    for (std::size_t i = 0; i < 17; ++i) {
        CHECK(game.fire(PlayerSide::Human, humanMisses[i]).outcome == ShotOutcome::Miss);
        CHECK(game.fire(PlayerSide::Computer, computerHits[i]).accepted());
    }
    CHECK(game.phase() == GamePhase::Finished);
    CHECK(game.winner() == PlayerSide::Computer);
    CHECK(game.shotCount() == 34);
    CHECK(game.boardForOwner(PlayerSide::Human)->allShipsSunk());
    CHECK(game.boardForOwner(PlayerSide::Computer)->remainingShipCount() == 5);

    game.reset();
    CHECK(game.phase() == GamePhase::Deployment);
    CHECK(game.boardForOwner(PlayerSide::Human)->cellState({0, 0}) == CellState::Water);
}

/**
 * @brief Exercise 64 repeatable shuffled full games using an independent
 *        fixture-based damage oracle.
 *
 * This is regression testing, not an opponent implementation. Each side's
 * precomputed sequence is unique, the oracle independently predicts every
 * hit/miss/sinking and the winner, and no artificial delay or GUI is used.
 */
void testShuffledGames()
{
    std::mt19937 rng(20261220U);
    std::size_t humanWins = 0;
    std::size_t computerWins = 0;

    for (int trial = 0; trial < 64; ++trial) {
        GameEngine game;
        deploy(game, PlayerSide::Human, fleetA);
        deploy(game, PlayerSide::Computer, fleetB);
        REQUIRE(game.startBattle() == StartResult::Started);

        std::array<std::array<Coordinate, 100>, 2> sequences{{
            orderedTargets(fleetB, true), orderedTargets(fleetA, true)
        }};
        for (auto &seq : sequences) {
            deterministicShuffle(seq, rng);
        }
        std::array<std::size_t, 2> used{};
        std::array<std::array<int, 5>, 2> damage{};
        std::array<int, 2> sunk{};
        std::size_t moves = 0;
        std::size_t side = 0;

        // This oracle advances its own side and damage independent of the
        // engine's reported turn or phase.
        while (sunk[0] < 5 && sunk[1] < 5) {
            REQUIRE(used[side] < sequences[side].size());
            const auto attacker = side == 0 ? PlayerSide::Human : PlayerSide::Computer;
            const Fleet &targetFleet = side == 0 ? fleetB : fleetA;
            const Coordinate target = sequences[side][used[side]++];
            const auto slot = expectedShip(targetFleet, target);
            ShotOutcome expected = ShotOutcome::Miss;
            if (slot) {
                ++damage[side][*slot];
                expected = ShotOutcome::Hit;
                if (damage[side][*slot] == targetFleet[*slot].length) {
                    expected = ShotOutcome::Sunk;
                    ++sunk[side];
                }
            }

            CHECK(game.phase() == GamePhase::Battle);
            CHECK(game.currentTurn() == attacker);
            const auto actual = game.fire(attacker, target);
            CHECK(actual.outcome == expected);
            if (expected == ShotOutcome::Sunk && slot) {
                verifySunk(actual, targetFleet[*slot]);
            } else {
                CHECK(!actual.sunkShip);
            }
            ++moves;
            CHECK(game.shotCount() == moves);
            const auto record = game.historyAt(moves - 1);
            REQUIRE(record);
            CHECK(record->attacker == attacker && record->target == target);
            CHECK(record->report.outcome == expected);
            side = std::size_t{1} - side;
        }

        const PlayerSide expectedWinner = sunk[0] == 5 ? PlayerSide::Human : PlayerSide::Computer;
        CHECK(game.phase() == GamePhase::Finished);
        CHECK(game.winner() == expectedWinner);
        CHECK(!game.currentTurn());
        CHECK(moves <= 199);
        CHECK(game.boardForOwner(PlayerSide::Human)->shotCount() == used[1]);
        CHECK(game.boardForOwner(PlayerSide::Computer)->shotCount() == used[0]);
        CHECK(game.fire(PlayerSide::Human, {0, 0}).outcome == ShotOutcome::BattleNotActive);
        CHECK(game.shotCount() == moves);
        if (expectedWinner == PlayerSide::Human) {
            ++humanWins;
        } else {
            ++computerWins;
        }
    }
    CHECK(humanWins + computerWins == 64);
    CHECK(humanWins > 0 && computerWins > 0);
    std::cout << "Fixture simulations: 64 games, "
              << humanWins << " human wins, " << computerWins << " computer wins\n";
}

} // namespace

/*
 * Keep every Stage 4 case, using the shared reporter and named registration.
 * The shuffled sequence now uses the explicit test-only mapping algorithm.
 */
void battleships::tests::runStage04(Runner &runner)
{
    runner.runCase("stage04.board_combat", testBoardCombat);
    runner.runCase("stage04.deployment_start", testDeploymentAndStart);
    runner.runCase("stage04.turn_rejections_history", testTurnRejectionsAndHistory);
    runner.runCase("stage04.hidden_information", testHiddenInformation);
    runner.runCase("stage04.victory_reset", testVictoryAndReset);
    runner.runCase("stage04.shuffled_games", testShuffledGames);
}
