#include "fleetdeployment.h"
#include "test_fixtures.h"
#include "test_support.h"

#include <array>
#include <limits>
#include <iostream>
#include <random>
#include <set>
#include <string>

namespace {

using namespace battleships;
using namespace battleships::tests;

/**
 * @brief Compare the exact legal fleet with an independently specified fixture.
 * @param board Actual owner board.
 * @param fleet Expected geometry.
 */
void verifyFleet(const Board &board, const Fleet &fleet)
{
    CHECK(board.deployedShipCount() == 5U);
    CHECK(board.occupiedSquareCount() == 17);
    CHECK(board.isFleetComplete());
    CHECK(board.shotCount() == 0U);
    for (const auto &expected : fleet) {
        const auto *actual = board.shipOfType(expected.type);
        REQUIRE(actual);
        CHECK(actual->origin() == expected.origin);
        CHECK(actual->orientation() == expected.orientation);
        CHECK(actual->length() == expected.length);
    }
    const auto cells = board.cellStates();
    for (int row = 0; row < 10; ++row) {
        for (int column = 0; column < 10; ++column) {
            const bool occupied = expectedShip(fleet, {row, column}).has_value();
            CHECK(cells[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)]
                  == (occupied ? CellState::Ship : CellState::Water));
        }
    }
}

/**
 * @brief Independently predict new placement or repositioning for one fixture.
 * @param fleet Existing complete fixture.
 * @param slot Edited ship index, excluded from overlap detection.
 * @param proposed New fixture geometry.
 * @return Expected placement outcome.
 */
PlacementResult predictEdit(const Fleet &fleet, std::size_t slot, const FixtureShip &proposed)
{
    for (int i = 0; i < proposed.length; ++i) {
        const auto cell = fixtureCoordinate(proposed, i);
        if (cell.row < 0 || cell.row >= 10 || cell.column < 0 || cell.column >= 10) {
            return PlacementResult::OutOfBounds;
        }
    }
    for (int i = 0; i < proposed.length; ++i) {
        const auto occupied = expectedShip(fleet, fixtureCoordinate(proposed, i));
        if (occupied && *occupied != slot) {
            return PlacementResult::Overlap;
        }
    }
    return PlacementResult::Success;
}

/**
 * @brief Exhaust all origins on board plus one-cell halo, both orientations,
 *        all five existing ships on both independent owner fixtures.
 *
 * Preview must be read-only; successful edits must replace only one ship;
 * rejected edits must preserve the entire old fleet, including exact geometry.
 */
void testAllRepositions()
{
    GameEngine original;
    deploy(original, PlayerSide::Human, fleetA);
    deploy(original, PlayerSide::Computer, fleetB);
    std::size_t attempts = 0;
    std::size_t legal = 0;
    std::size_t overlaps = 0;
    std::size_t bounds = 0;

    for (const auto side : {PlayerSide::Human, PlayerSide::Computer}) {
        const auto &fleet = side == PlayerSide::Human ? fleetA : fleetB;
        const auto other = side == PlayerSide::Human ? PlayerSide::Computer : PlayerSide::Human;
        const auto originalGrid = original.boardForOwner(side)->cellStates();
        const auto otherGrid = original.boardForOwner(other)->cellStates();
        for (std::size_t slot = 0; slot < fleet.size(); ++slot) {
            for (const auto orientation : orientations) {
                for (int row = -1; row <= 10; ++row) {
                    for (int column = -1; column <= 10; ++column) {
                        ++attempts;
                        const FixtureShip proposed{fleet[slot].type, {row, column},
                                                   orientation, fleet[slot].length};
                        const auto expected = predictEdit(fleet, slot, proposed);
                        GameEngine game = original;
                        CHECK(game.canSetShipPlacement(side, proposed.type, proposed.origin,
                                                       orientation) == expected);
                        CHECK(game.boardForOwner(side)->cellStates() == originalGrid);
                        CHECK(game.setShipPlacement(side, proposed.type, proposed.origin,
                                                    orientation) == expected);
                        Fleet result = fleet;
                        if (expected == PlacementResult::Success) {
                            ++legal;
                            result[slot] = proposed;
                        } else if (expected == PlacementResult::Overlap) {
                            ++overlaps;
                        } else {
                            ++bounds;
                        }
                        verifyFleet(*game.boardForOwner(side), result);
                        CHECK(game.boardForOwner(other)->cellStates() == otherGrid);
                        CHECK(game.phase() == GamePhase::Deployment);
                        CHECK(game.shotCount() == 0U && !game.currentTurn());
                    }
                }
            }
        }
    }
    CHECK(attempts == 2880U);
    CHECK(legal > 0U && overlaps > 0U && bounds == 1360U);
    CHECK(legal + overlaps + bounds == attempts);
    std::cout << "  Reposition candidates: " << attempts << ", " << legal
              << " legal, " << overlaps << " overlaps, " << bounds << " out of bounds\n";
}

/**
 * @brief Verify new placement, removal, invalid inputs, duplicate semantics,
 *        and exact phase guards both before and after confirmation.
 */
void testEditingLifecycle()
{
    GameEngine game;
    const auto type = ShipType::AircraftCarrier;
    const auto human = PlayerSide::Human;
    const auto computer = PlayerSide::Computer;
    CHECK(game.startBattle() == StartResult::IncompleteFleet);
    CHECK(!game.removeShip(human, type));
    CHECK(game.setShipPlacement(human, type, {0, 0}, Orientation::Horizontal)
          == PlacementResult::Success);
    CHECK(game.placeShip(human, type, {1, 0}, Orientation::Horizontal)
          == PlacementResult::AlreadyPlaced); // Legacy strict API unchanged.
    CHECK(game.canSetShipPlacement(human, type, {0, 1}, Orientation::Horizontal)
          == PlacementResult::Success); // Can overlap the old self.
    CHECK(game.boardForOwner(human)->shipOfType(type)->origin() == Coordinate{0, 0});
    CHECK(game.setShipPlacement(human, type, {0, 1}, Orientation::Horizontal)
          == PlacementResult::Success);
    CHECK(game.boardForOwner(human)->shipOfType(type)->origin() == Coordinate{0, 1});
    const auto before = game.boardForOwner(human)->cellStates();
    CHECK(game.setShipPlacement(human, type, {0, std::numeric_limits<int>::max()},
                                Orientation::Horizontal) == PlacementResult::OutOfBounds);
    CHECK(game.setShipPlacement(human, static_cast<ShipType>(99), {0, 0},
                                Orientation::Horizontal) == PlacementResult::InvalidShipType);
    CHECK(game.setShipPlacement(human, type, {0, 0}, static_cast<Orientation>(99))
          == PlacementResult::InvalidOrientation);
    CHECK(game.setShipPlacement(static_cast<PlayerSide>(99), type, {0, 0},
                                Orientation::Horizontal) == PlacementResult::InvalidPlayer);
    CHECK(game.boardForOwner(human)->cellStates() == before);
    CHECK(!game.removeShip(human, static_cast<ShipType>(-1)));
    CHECK(!game.removeShip(static_cast<PlayerSide>(-1), type));
    CHECK(game.removeShip(human, type));
    CHECK(!game.removeShip(human, type));
    CHECK(game.boardForOwner(human)->deployedShipCount() == 0U);

    deploy(game, human, fleetA);
    CHECK(game.removeShip(human, ShipType::Destroyer));
    CHECK(game.startBattle() == StartResult::IncompleteFleet);
    CHECK(game.setShipPlacement(human, ShipType::Destroyer, {8, 9}, Orientation::Vertical)
          == PlacementResult::Success);
    std::mt19937 rng(12345U);
    CHECK(!game.autoDeployFleet(static_cast<PlayerSide>(-1), rng));
    CHECK(game.startBattle() == StartResult::IncompleteFleet); // Computer absent.
    REQUIRE(game.autoDeployFleet(computer, rng));
    REQUIRE(game.startBattle() == StartResult::Started);
    CHECK(game.currentTurn() == human);
    CHECK(game.shotCount() == 0U);
    for (const auto side : {human, computer}) {
        const auto grid = game.boardForOwner(side)->cellStates();
        CHECK(game.canSetShipPlacement(side, type, {0, 0}, Orientation::Horizontal)
              == PlacementResult::DeploymentClosed);
        CHECK(game.setShipPlacement(side, type, {0, 0}, Orientation::Horizontal)
              == PlacementResult::DeploymentClosed);
        CHECK(!game.removeShip(side, type));
        CHECK(!game.clearFleet(side));
        CHECK(!game.autoDeployFleet(side, rng));
        CHECK(game.boardForOwner(side)->cellStates() == grid);
    }
    const auto target = game.targetingView(human);
    REQUIRE(target);
    for (const auto &row : target->cells) {
        for (const auto cell : row) {
            CHECK(cell == TargetCellState::Unknown);
        }
    }
    for (const auto &ship : target->sunkShips) {
        CHECK(!ship);
    }
    // Direct standalone Board removal must also reject edits after incoming fire.
    Board board;
    deploy(board, fleetA);
    REQUIRE(board.receiveShot({0, 0}).accepted());
    CHECK(!board.removeShip(type));
    CHECK(board.shipOfType(type) != nullptr);
    game.reset();
    CHECK(game.phase() == GamePhase::Deployment && !game.currentTurn());
    CHECK(game.boardForOwner(human)->deployedShipCount() == 0U);
    CHECK(game.boardForOwner(computer)->deployedShipCount() == 0U);
}

/**
 * @brief Independently validate a generated fleet and serialize its geometry.
 * @param board Fully deployed candidate.
 * @return Identity-ordered origin/direction signature, or empty on missing ship.
 */
std::string verifyGenerated(const Board &board)
{
    Fleet fixture{};
    std::string signature;
    std::array<std::array<bool, 10>, 10> occupied{};
    for (std::size_t slot = 0; slot < expectedTypes.size(); ++slot) {
        const auto *actual = board.shipOfType(expectedTypes[slot]);
        CHECK(actual != nullptr);
        if (!actual) {
            return {};
        }
        fixture[slot] = {expectedTypes[slot], actual->origin(),
                         actual->orientation(), expectedLengths[slot]};
        CHECK(actual->length() == expectedLengths[slot]);
        CHECK(actual->orientation() == Orientation::Horizontal
              || actual->orientation() == Orientation::Vertical);
        signature += std::to_string(actual->origin().row) + ","
            + std::to_string(actual->origin().column)
            + (actual->orientation() == Orientation::Horizontal ? "H;" : "V;");
        for (int segment = 0; segment < fixture[slot].length; ++segment) {
            const auto p = fixtureCoordinate(fixture[slot], segment);
            const bool valid = p.row >= 0 && p.row < 10 && p.column >= 0 && p.column < 10;
            CHECK(valid);
            if (!valid) {
                return {};
            }
            auto &cell = occupied[static_cast<std::size_t>(p.row)][static_cast<std::size_t>(p.column)];
            CHECK(!cell);
            cell = true;
        }
    }
    verifyFleet(board, fixture);
    return signature;
}

/**
 * @brief Verify random generation on both sides over many explicit seeds.
 *
 * Check every generated fleet independently; test determinism with an identical
 * seed in the current standard-library implementation, not exact platform order.
 */
void testGeneratedFleets()
{
    std::set<std::string> distinct;
    constexpr unsigned seeds = 256U;
    for (unsigned seed = 0; seed < seeds; ++seed) {
        std::mt19937 rng(seed);
        GameEngine game;
        // An incomplete deployment must be replaced, not appended to.
        REQUIRE(game.placeShip(PlayerSide::Human, ShipType::Destroyer, {0, 0},
                               Orientation::Horizontal) == PlacementResult::Success);
        REQUIRE(game.autoDeployFleet(PlayerSide::Human, rng));
        distinct.insert(verifyGenerated(*game.boardForOwner(PlayerSide::Human)));
        const auto before = game.boardForOwner(PlayerSide::Human)->cellStates();
        REQUIRE(game.autoDeployFleet(PlayerSide::Computer, rng));
        distinct.insert(verifyGenerated(*game.boardForOwner(PlayerSide::Computer)));
        CHECK(game.boardForOwner(PlayerSide::Human)->cellStates() == before);
        CHECK(game.startBattle() == StartResult::Started);
    }
    CHECK(distinct.size() > 1U);
    std::cout << "  Generated " << 2U * seeds << " complete fleets; " << distinct.size()
              << " distinct geometry signatures\n";
    std::mt19937 first(987654U), second(987654U);
    const auto a = generateRandomFleet(first);
    const auto b = generateRandomFleet(second);
    REQUIRE(a && b);
    CHECK(verifyGenerated(*a) == verifyGenerated(*b));
}

} // namespace

/**
 * @brief Register the Stage 7 Qt-independent deployment regression cases.
 * @param runner Shared test runner.
 */
void battleships::tests::runStage07(Runner &runner)
{
    runner.runCase("stage07.reposition_candidates", testAllRepositions);
    runner.runCase("stage07.editing_lifecycle", testEditingLifecycle);
    runner.runCase("stage07.generated_fleets", testGeneratedFleets);
}
