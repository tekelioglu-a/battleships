#include "test_fixtures.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <iostream>
#include <limits>
#include <optional>
#include <vector>

namespace {

using namespace battleships;
using namespace battleships::tests;

// Independent 10 x 10 oracle masks, not derived from Board or Ship.
using Mask = std::bitset<100>;
using Damage = std::array<int, 5>;

/** @brief Independently generated candidate and its expected occupied cells. */
struct Placement
{
    FixtureShip ship;
    Mask mask;
};

/**
 * @brief Convert a known valid test coordinate to a row-major mask index.
 * @param position Coordinate with both indices in [0, 9].
 * @return Integer index in [0, 99].
 */
std::size_t indexOf(Coordinate position) noexcept
{
    return static_cast<std::size_t>(position.row * 10 + position.column);
}

/**
 * @brief Check fixture geometry without any production geometry function.
 * @param ship Candidate with expected positive fleet length and valid direction.
 * @return True if the complete segment fits the independent 10 x 10 board.
 *
 * Reject invalid origins before subtracting or adding length, including
 * extreme signed integer values.
 */
bool fits(const FixtureShip &ship) noexcept
{
    const auto position = ship.origin;
    if (position.row < 0 || position.row >= 10
        || position.column < 0 || position.column >= 10) {
        return false;
    }
    return ship.orientation == Orientation::Horizontal
        ? ship.length <= 10 - position.column
        : ship.length <= 10 - position.row;
}

/**
 * @brief Construct an independent occupied-cell mask for legal geometry.
 * @param ship Known valid fixture.
 * @return Mask with exactly the expected length's bits set.
 */
Mask maskFor(const FixtureShip &ship)
{
    Mask mask;
    for (int segment = 0; segment < ship.length; ++segment) {
        mask.set(indexOf(fixtureCoordinate(ship, segment)));
    }
    return mask;
}

/**
 * @brief Enumerate the complete finite universe of legal single placements.
 * @return 760 independent fixtures across five types, two directions,
 *         and every possible in-board origin.
 */
std::vector<Placement> allPlacements()
{
    std::vector<Placement> result;
    for (std::size_t type = 0; type < expectedTypes.size(); ++type) {
        for (const auto direction : orientations) {
            for (int row = 0; row < 10; ++row) {
                for (int column = 0; column < 10; ++column) {
                    FixtureShip candidate{expectedTypes[type], {row, column},
                                          direction, expectedLengths[type]};
                    if (fits(candidate)) {
                        result.push_back({candidate, maskFor(candidate)});
                    }
                }
            }
        }
    }
    return result;
}

/**
 * @brief Compare a production ship against an independent fixture.
 * @param actual Non-owning ship pointer, permitted to be null.
 * @param expected Independently described geometry.
 * @return True only when every stored attribute agrees.
 */
bool matches(const Ship *actual, const FixtureShip &expected) noexcept
{
    return actual && actual->type() == expected.type
        && actual->origin() == expected.origin
        && actual->orientation() == expected.orientation
        && actual->length() == expected.length;
}

/**
 * @brief Try every origin in the board and its one-cell boundary halo,
 *        using both Board and GameEngine for both fleet owners.
 *
 * Covers every possible legal individual placement, all invalid origins in
 * [-1,10] × [-1,10], and confirms preview purity, successful cell occupancy
 * and failure atomicity. Extreme signed inputs are tested separately.
 */
void testIndividualPlacements()
{
    std::size_t accepted = 0;
    std::size_t rejected = 0;
    for (std::size_t type = 0; type < expectedTypes.size(); ++type) {
        for (const auto direction : orientations) {
            for (int row = -1; row <= 10; ++row) {
                for (int column = -1; column <= 10; ++column) {
                    const FixtureShip fixture{
                        expectedTypes[type], {row, column}, direction, expectedLengths[type]
                    };
                    const bool legal = fits(fixture);
                    const auto expected = legal ? PlacementResult::Success
                                                : PlacementResult::OutOfBounds;
                    Board board;
                    // Capture the actual empty state before the read-only preview.
                    const auto emptyGrid = board.cellStates();
                    CHECK(board.canPlaceShip(fixture.type, fixture.origin, direction) == expected);
                    CHECK(board.cellStates() == emptyGrid);
                    CHECK(board.deployedShipCount() == 0);
                    CHECK(board.placeShip(fixture.type, fixture.origin, direction) == expected);
                    CHECK(board.shotCount() == 0);

                    if (legal) {
                        ++accepted;
                        CHECK(matches(board.shipOfType(fixture.type), fixture));
                        CHECK(board.deployedShipCount() == 1);
                        CHECK(board.occupiedSquareCount() == fixture.length);
                        const Mask mask = maskFor(fixture);
                        const auto actualGrid = board.cellStates();
                        // Every cell of every valid ship placement is compared
                        // against the oracle, not only the start/end positions.
                        for (int r = 0; r < 10; ++r) {
                            for (int c = 0; c < 10; ++c) {
                                const Coordinate p{r, c};
                                const bool occupied = mask.test(indexOf(p));
                                CHECK(actualGrid[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)]
                                      == (occupied ? CellState::Ship : CellState::Water));
                                CHECK((board.shipAt(p) != nullptr) == occupied);
                            }
                        }
                    } else {
                        ++rejected;
                        CHECK(board.deployedShipCount() == 0);
                        CHECK(board.occupiedSquareCount() == 0);
                        CHECK(board.cellStates() == emptyGrid);
                    }

                    GameEngine game;
                    // Both boards must honor exactly the same placement rules.
                    for (const auto side : {PlayerSide::Human, PlayerSide::Computer}) {
                        CHECK(game.canPlaceShip(side, fixture.type, fixture.origin, direction) == expected);
                        CHECK(game.boardForOwner(side)->deployedShipCount() == 0);
                        CHECK(game.placeShip(side, fixture.type, fixture.origin, direction) == expected);
                        CHECK(game.boardForOwner(side)->cellStates() == board.cellStates());
                    }
                    CHECK(game.phase() == GamePhase::Deployment);
                    CHECK(game.shotCount() == 0);
                }
            }
        }
    }
    CHECK(accepted == 760);
    CHECK(rejected == 680);
    std::cout << "  Single placement candidates: " << accepted << " legal, "
              << rejected << " rejected (board plus both engine owners)\n";
}

/**
 * @brief Test representative extreme coordinates and explicitly invalid enums.
 *
 * The full domain of signed integer inputs is enormous. Boundary partitions
 * [INT_MIN,-2,-1,0,9,10,11,INT_MAX] exercise extremes and edge neighbors.
 * Also confirm documented invalid-type/orientation/duplicate precedence.
 */
void testInvalidInputPartitions()
{
    constexpr std::array<int, 8> values{{
        std::numeric_limits<int>::min(), -2, -1, 0, 9, 10, 11,
        std::numeric_limits<int>::max()
    }};

    for (std::size_t type = 0; type < expectedTypes.size(); ++type) {
        for (const auto orientation : orientations) {
            for (const int row : values) {
                for (const int column : values) {
                    const FixtureShip fixture{expectedTypes[type], {row, column},
                                              orientation, expectedLengths[type]};
                    Board board;
                    const auto expected = fits(fixture) ? PlacementResult::Success
                                                        : PlacementResult::OutOfBounds;
                    CHECK(board.canPlaceShip(fixture.type, fixture.origin, orientation) == expected);
                    CHECK(board.placeShip(fixture.type, fixture.origin, orientation) == expected);
                    CHECK(board.deployedShipCount() == (expected == PlacementResult::Success ? 1U : 0U));
                    CHECK(board.shotCount() == 0);
                }
            }
        }
    }

    Board board;
    REQUIRE(board.placeShip(ShipType::AircraftCarrier, {0, 0}, Orientation::Horizontal)
            == PlacementResult::Success);
    const auto before = board.cellStates();
    for (const int invalid : {std::numeric_limits<int>::min(), -1, 5, 999,
                              std::numeric_limits<int>::max()}) {
        const auto badType = static_cast<ShipType>(invalid);
        CHECK(board.canPlaceShip(badType, {-1, -1}, static_cast<Orientation>(-1))
              == PlacementResult::InvalidShipType);
        CHECK(board.placeShip(badType, {0, 0}, Orientation::Horizontal)
              == PlacementResult::InvalidShipType);
        const auto badOrientation = static_cast<Orientation>(invalid);
        CHECK(board.placeShip(ShipType::AircraftCarrier, {-1, 0}, badOrientation)
              == PlacementResult::InvalidOrientation);
        CHECK(board.canPlaceShip(ShipType::Destroyer, {0, 0}, badOrientation)
              == PlacementResult::InvalidOrientation);
        CHECK(board.cellStates() == before);
    }
    CHECK(board.placeShip(ShipType::AircraftCarrier, {-1, 0}, Orientation::Horizontal)
          == PlacementResult::AlreadyPlaced);
    CHECK(board.cellStates() == before);
    CHECK(board.deployedShipCount() == 1);
}

/**
 * @brief Exhaust the ordered Cartesian product of all legal candidates.
 *
 * All 760 × 760 pairs are tried. The independent occupied-cell masks decide
 * overlap, including perpendicular crossings and all touching patterns.
 * Same identities always reject as duplicates before overlap. Verify exact
 * stored geometry and counts after both preview and insertion, so neither
 * a failed request nor a successful preview can partially change the fleet.
 */
void testAllPlacementPairs()
{
    const auto placements = allPlacements();
    REQUIRE(placements.size() == 760);
    std::size_t pairs = 0;
    std::size_t duplicates = 0;
    std::size_t overlaps = 0;
    std::size_t legal = 0;

    for (const auto &first : placements) {
        Board initial;
        REQUIRE(initial.placeShip(first.ship.type, first.ship.origin, first.ship.orientation)
                == PlacementResult::Success);

        for (const auto &second : placements) {
            ++pairs;
            PlacementResult expected = PlacementResult::Success;
            if (first.ship.type == second.ship.type) {
                ++duplicates;
                expected = PlacementResult::AlreadyPlaced;
            } else if ((first.mask & second.mask).any()) {
                ++overlaps;
                expected = PlacementResult::Overlap;
            } else {
                ++legal;
            }

            Board board = initial;
            CHECK(board.canPlaceShip(second.ship.type, second.ship.origin, second.ship.orientation)
                  == expected);
            // A preview must not alter the single stored ship or its counts.
            CHECK(board.deployedShipCount() == 1);
            CHECK(matches(board.shipOfType(first.ship.type), first.ship));
            CHECK(board.occupiedSquareCount() == first.ship.length);
            CHECK(board.placeShip(second.ship.type, second.ship.origin, second.ship.orientation)
                  == expected);
            CHECK(matches(board.shipOfType(first.ship.type), first.ship));
            CHECK(board.shotCount() == 0);

            if (expected == PlacementResult::Success) {
                CHECK(board.deployedShipCount() == 2);
                CHECK(board.occupiedSquareCount() == first.ship.length + second.ship.length);
                CHECK(matches(board.shipOfType(second.ship.type), second.ship));
            } else {
                CHECK(board.deployedShipCount() == 1);
                CHECK(board.occupiedSquareCount() == first.ship.length);
                if (first.ship.type != second.ship.type) {
                    CHECK(board.shipOfType(second.ship.type) == nullptr);
                }
            }
        }
    }

    CHECK(pairs == 577600);
    CHECK(duplicates == 117600);
    CHECK(legal + overlaps == 460000);
    CHECK(overlaps > 0 && legal > 0);
    std::cout << "  Ordered placement pairs: " << pairs << ", " << legal << " legal, "
              << overlaps << " overlaps, " << duplicates << " duplicate identities\n";
}

/**
 * @brief Extend an anchored ship to a complete legal fixture fleet.
 * @param anchor Legal single placement.
 * @param placements Exhaustive candidate universe, ordered independently.
 * @return Full geometry or nullopt if the deterministic fixture search fails.
 *
 * This is test-fixture generation using mask intersections, not a production
 * automatic deployment algorithm or Board calls.
 */
std::optional<Fleet> completeFleet(const Placement &anchor,
                                   const std::vector<Placement> &placements)
{
    Fleet fleet{};
    Mask occupied = anchor.mask;
    for (std::size_t slot = 0; slot < expectedTypes.size(); ++slot) {
        if (expectedTypes[slot] == anchor.ship.type) {
            fleet[slot] = anchor.ship;
            continue;
        }
        const auto candidate = std::find_if(placements.begin(), placements.end(),
            [&](const Placement &p) {
                return p.ship.type == expectedTypes[slot] && (p.mask & occupied).none();
            });
        if (candidate == placements.end()) {
            return std::nullopt;
        }
        fleet[slot] = candidate->ship;
        occupied |= candidate->mask;
    }
    return fleet;
}

/**
 * @brief Test every deployment order for two independently known layouts.
 *
 * There are 5! = 120 possible orderings per fixture. The expected result is
 * always the same full fleet, despite different insertion order.
 */
void testFleetPlacementOrders()
{
    std::size_t orders = 0;
    for (const auto &fleet : {fleetA, fleetB}) {
        std::array<std::size_t, 5> order{{0, 1, 2, 3, 4}};
        do {
            Board board;
            for (std::size_t count = 0; count < order.size(); ++count) {
                const auto &ship = fleet[order[count]];
                CHECK(board.canPlaceShip(ship.type, ship.origin, ship.orientation)
                      == PlacementResult::Success);
                CHECK(board.placeShip(ship.type, ship.origin, ship.orientation)
                      == PlacementResult::Success);
                CHECK(board.deployedShipCount() == count + 1);
                CHECK(board.isFleetComplete() == (count + 1 == order.size()));
                CHECK(board.placeShip(ship.type, ship.origin, ship.orientation)
                      == PlacementResult::AlreadyPlaced);
            }
            CHECK(board.occupiedSquareCount() == 17);
            for (const auto &ship : fleet) {
                CHECK(matches(board.shipOfType(ship.type), ship));
            }
            ++orders;
        } while (std::next_permutation(order.begin(), order.end()));
    }
    CHECK(orders == 240);
    std::cout << "  Complete fixture deployment orders: " << orders << '\n';
}

/**
 * @brief Test every segment-hit permutation of every legal ship placement.
 *
 * Each anchored geometry is extended independently to a five-ship fixture.
 * Copy the undamaged board for every permutation. No sinking before the last
 * distinct segment, no duplicate damage, no collateral marks, exactly one
 * ship lost and announced geometry equal to the oracle.
 */
void testAllSinkingOrders()
{
    const auto placements = allPlacements();
    REQUIRE(placements.size() == 760);
    std::size_t orders = 0;
    std::size_t repeats = 0;
    for (const auto &anchor : placements) {
        const auto fleet = completeFleet(anchor, placements);
        REQUIRE(fleet);
        Board baseline;
        deploy(baseline, *fleet);
        REQUIRE(baseline.isFleetComplete());

        // Only the first length entries participate in the permutation.
        std::array<int, 5> segments{{0, 1, 2, 3, 4}};
        const auto n = static_cast<std::size_t>(anchor.ship.length);
        do {
            Board board = baseline;
            Mask fired;
            for (std::size_t hit = 0; hit < n; ++hit) {
                const Coordinate p = fixtureCoordinate(anchor.ship, segments[hit]);
                const auto report = board.receiveShot(p);
                fired.set(indexOf(p));
                const bool final = hit + 1 == n;
                CHECK(report.accepted());
                CHECK(report.outcome == (final ? ShotOutcome::Sunk : ShotOutcome::Hit));
                if (final) {
                    verifySunk(report, anchor.ship);
                } else {
                    CHECK(!report.sunkShip);
                }
                CHECK(board.isShipSunk(anchor.ship.type) == final);
                CHECK(board.remainingShipCount() == (final ? 4U : 5U));
                CHECK(!board.allShipsSunk());

                // A repeated shot must neither consume another mark nor
                // silently convert a partial hit into a sinking.
                CHECK(board.receiveShot(p).outcome == ShotOutcome::AlreadyTargeted);
                CHECK(board.shotCount() == hit + 1);
                ++repeats;
                for (int segment = 0; segment < anchor.ship.length; ++segment) {
                    const Coordinate cell = fixtureCoordinate(anchor.ship, segment);
                    const CellState expected = final ? CellState::Sunk
                        : (fired.test(indexOf(cell)) ? CellState::Hit : CellState::Ship);
                    CHECK(board.cellState(cell) == expected);
                }
            }
            // The only confirmed sunk ship must be the anchor. All other
            // fleet members retain their exact geometry and no segment mark.
            const auto view = board.targetingView();
            for (std::size_t slot = 0; slot < fleet->size(); ++slot) {
                const auto &ship = (*fleet)[slot];
                const bool anchored = ship.type == anchor.ship.type;
                CHECK(view.sunkShips[slot].has_value() == anchored);
                if (!anchored) {
                    CHECK(!board.isShipSunk(ship.type));
                    for (int segment = 0; segment < ship.length; ++segment) {
                        CHECK(!board.wasTargeted(fixtureCoordinate(ship, segment)));
                    }
                }
            }
            ++orders;
        } while (std::next_permutation(segments.begin(), segments.begin() + anchor.ship.length));
    }
    CHECK(orders == 20040);
    CHECK(repeats == 91920);
    std::cout << "  Segment-hit permutations: " << orders
              << ", immediate repeated shots rejected: " << repeats << '\n';
}

/**
 * @brief Test every complete fleet sinking order for each possible winning side.
 *
 * The opposing non-winning side fires at water. For all 120 orders per
 * winner, verify every expected sunk identity, the surviving count, the
 * non-winning turn change and precisely the fifth sinking's victory.
 */
void testEveryVictoryOrder()
{
    std::size_t games = 0;
    for (const auto winner : {PlayerSide::Human, PlayerSide::Computer}) {
        const auto loser = winner == PlayerSide::Human ? PlayerSide::Computer : PlayerSide::Human;
        const auto &defendingFleet = winner == PlayerSide::Human ? fleetB : fleetA;
        const auto &winningFleet = winner == PlayerSide::Human ? fleetA : fleetB;
        const auto misses = orderedTargets(winningFleet, true);
        std::array<std::size_t, 5> order{{0, 1, 2, 3, 4}};

        do {
            GameEngine game;
            deploy(game, PlayerSide::Human, fleetA);
            deploy(game, PlayerSide::Computer, fleetB);
            REQUIRE(game.startBattle() == StartResult::Started);
            std::size_t losses = 0;
            std::size_t hits = 0;
            std::size_t missIndex = 0;

            // The human always starts; if the computer is the intended
            // winner the human must first consume a legal miss.
            if (winner == PlayerSide::Computer) {
                REQUIRE(game.fire(loser, misses[missIndex++]).outcome == ShotOutcome::Miss);
            }

            for (const auto slot : order) {
                const auto &ship = defendingFleet[slot];
                for (int segment = 0; segment < ship.length; ++segment) {
                    CHECK(game.currentTurn() == winner);
                    const auto report = game.fire(winner, fixtureCoordinate(ship, segment));
                    ++hits;
                    if (segment + 1 == ship.length) {
                        verifySunk(report, ship);
                        ++losses;
                    } else {
                        CHECK(report.outcome == ShotOutcome::Hit);
                    }
                    CHECK(game.boardForOwner(loser)->remainingShipCount() == 5U - losses);
                    if (losses < 5) {
                        CHECK(!game.winner() && game.phase() == GamePhase::Battle);
                        CHECK(game.currentTurn() == loser);
                        REQUIRE(game.fire(loser, misses[missIndex++]).outcome == ShotOutcome::Miss);
                    }
                }
            }

            CHECK(hits == 17);
            CHECK(game.phase() == GamePhase::Finished);
            CHECK(game.winner() == winner);
            CHECK(!game.currentTurn());
            CHECK(game.shotCount() == (winner == PlayerSide::Human ? 33U : 34U));
            CHECK(game.boardForOwner(winner)->remainingShipCount() == 5);
            CHECK(game.boardForOwner(loser)->allShipsSunk());
            CHECK(game.finalReveal(winner).has_value());
            CHECK(game.finalReveal(loser).has_value());
            const auto before = game.shotCount();
            CHECK(game.fire(loser, {0, 0}).outcome == ShotOutcome::BattleNotActive);
            CHECK(game.fire(winner, {0, 0}).outcome == ShotOutcome::BattleNotActive);
            CHECK(game.shotCount() == before);
            ++games;
        } while (std::next_permutation(order.begin(), order.end()));
    }
    CHECK(games == 240);
    std::cout << "  Complete victory-order games: " << games << " (120 per winning side)\n";
}

/**
 * @brief Generate a varied complete fixture using independent candidate masks.
 * @param rng Explicitly-seeded test random engine.
 * @param placements Legal candidate universe.
 * @return Fixture with disjoint ships, or nullopt if no candidate found.
 *
 * Randomize the candidate order in test code, then select the first disjoint
 * candidate of each type. This does not implement runtime automatic setup.
 */
std::optional<Fleet> variedFixture(std::mt19937 &rng,
                                   const std::vector<Placement> &placements)
{
    auto shuffled = placements;
    deterministicShuffle(shuffled, rng);
    return completeFleet(shuffled.front(), shuffled);
}

/**
 * @brief Check both the owner grid and restricted attack observations
 *        against an independent fixture/shot/damage oracle.
 * @param game Current rules engine.
 * @param owner Board owner being checked.
 * @param fleet Independent expected layout.
 * @param incoming Oracle mask of previously accepted incoming targets.
 * @param damage Oracle number of targeted segments for each ship.
 */
void verifyModel(const GameEngine &game, PlayerSide owner, const Fleet &fleet,
                 const Mask &incoming, const Damage &damage)
{
    const auto *board = game.boardForOwner(owner);
    const auto attacker = owner == PlayerSide::Human ? PlayerSide::Computer : PlayerSide::Human;
    const auto view = game.targetingView(attacker);
    REQUIRE(board && view);
    const auto grid = board->cellStates();
    CHECK(board->shotCount() == incoming.count());

    std::size_t remaining = 0;
    for (std::size_t slot = 0; slot < fleet.size(); ++slot) {
        const bool sunk = damage[slot] == fleet[slot].length;
        if (!sunk) {
            ++remaining;
        }
        CHECK(board->isShipSunk(fleet[slot].type) == sunk);
        CHECK(view->sunkShips[slot].has_value() == sunk);
        if (sunk) {
            CHECK(matches(view->sunkShips[slot] ? &*view->sunkShips[slot] : nullptr, fleet[slot]));
        }
    }
    CHECK(board->remainingShipCount() == remaining);

    // Inspect all cells, including undiscovered positions, against a model
    // that never calls the production board for expected values.
    for (int row = 0; row < 10; ++row) {
        for (int column = 0; column < 10; ++column) {
            const Coordinate pos{row, column};
            const auto ship = expectedShip(fleet, pos);
            const bool marked = incoming.test(indexOf(pos));
            CellState ownerState = ship ? CellState::Ship : CellState::Water;
            TargetCellState targetState = TargetCellState::Unknown;
            if (marked) {
                if (!ship) {
                    ownerState = CellState::Miss;
                    targetState = TargetCellState::Miss;
                } else if (damage[*ship] == fleet[*ship].length) {
                    ownerState = CellState::Sunk;
                    targetState = TargetCellState::Sunk;
                } else {
                    ownerState = CellState::Hit;
                    targetState = TargetCellState::Hit;
                }
            }
            const auto r = static_cast<std::size_t>(row);
            const auto c = static_cast<std::size_t>(column);
            CHECK(grid[r][c] == ownerState);
            CHECK(view->cells[r][c] == targetState);
            CHECK(board->wasTargeted(pos) == marked);
        }
    }
}

/**
 * @brief Model-check diverse deterministic full battles with injected rejects.
 *
 * Both fixture layouts and shot orders vary from game to game. An independent
 * mask/damage oracle predicts outcomes; snapshots of both complete grids,
 * both restricted views and surviving counts are checked after every accepted
 * shot, as well as after an invalid/wrong-turn/repeated-rejection batch.
 */
void testVariedFullGames()
{
    const auto placements = allPlacements();
    REQUIRE(placements.size() == 760);
    std::mt19937 rng(0x5A17E202U);
    constexpr std::size_t gameCount = 32;
    std::size_t acceptedMoves = 0;
    std::size_t injectedRepeats = 0;
    std::size_t humanWins = 0;
    std::size_t computerWins = 0;

    for (std::size_t trial = 0; trial < gameCount; ++trial) {
        const auto human = variedFixture(rng, placements);
        const auto computer = variedFixture(rng, placements);
        REQUIRE(human && computer);
        const std::array<Fleet, 2> fleets{{*human, *computer}};
        GameEngine game;
        deploy(game, PlayerSide::Human, fleets[0]);
        deploy(game, PlayerSide::Computer, fleets[1]);
        REQUIRE(game.startBattle() == StartResult::Started);

        std::array<std::array<Coordinate, 100>, 2> moves{{
            orderedTargets(fleets[1], true), orderedTargets(fleets[0], true)
        }};
        for (auto &sequence : moves) {
            deterministicShuffle(sequence, rng);
        }
        std::array<std::size_t, 2> cursor{};
        std::array<Mask, 2> incoming{};
        std::array<Damage, 2> damage{};
        std::array<int, 2> sunk{};
        const std::array<PlayerSide, 2> sides{{PlayerSide::Human, PlayerSide::Computer}};
        std::size_t turn = 0;
        std::size_t history = 0;

        while (sunk[0] < 5 && sunk[1] < 5) {
            const std::size_t defender = std::size_t{1} - turn;
            REQUIRE(cursor[turn] < moves[turn].size());
            const auto actor = sides[turn];
            CHECK(game.phase() == GamePhase::Battle);
            CHECK(game.currentTurn() == actor);
            CHECK(game.fire(sides[defender], {0, 0}).outcome == ShotOutcome::WrongTurn);
            CHECK(game.fire(actor, {-1, 10}).outcome == ShotOutcome::InvalidCoordinate);
            if (cursor[turn] > 0) {
                CHECK(game.fire(actor, moves[turn][cursor[turn] - 1]).outcome
                      == ShotOutcome::AlreadyTargeted);
                ++injectedRepeats;
            }
            CHECK(game.shotCount() == history);
            CHECK(game.currentTurn() == actor && !game.winner());
            verifyModel(game, sides[0], fleets[0], incoming[0], damage[0]);
            verifyModel(game, sides[1], fleets[1], incoming[1], damage[1]);

            const Coordinate p = moves[turn][cursor[turn]++];
            REQUIRE(!incoming[defender].test(indexOf(p)));
            incoming[defender].set(indexOf(p));
            const auto slot = expectedShip(fleets[defender], p);
            ShotOutcome expected = ShotOutcome::Miss;
            if (slot) {
                ++damage[defender][*slot];
                expected = ShotOutcome::Hit;
                if (damage[defender][*slot] == fleets[defender][*slot].length) {
                    expected = ShotOutcome::Sunk;
                    ++sunk[defender];
                }
            }

            const auto actual = game.fire(actor, p);
            CHECK(actual.outcome == expected);
            if (expected == ShotOutcome::Sunk && slot) {
                verifySunk(actual, fleets[defender][*slot]);
            } else {
                CHECK(!actual.sunkShip);
            }
            const auto record = game.historyAt(history++);
            REQUIRE(record);
            CHECK(record->attacker == actor && record->target == p);
            CHECK(record->report.outcome == expected);
            if (expected == ShotOutcome::Sunk && slot) {
                verifySunk(record->report, fleets[defender][*slot]);
            } else {
                CHECK(!record->report.sunkShip);
            }
            CHECK(game.shotCount() == history);
            verifyModel(game, sides[0], fleets[0], incoming[0], damage[0]);
            verifyModel(game, sides[1], fleets[1], incoming[1], damage[1]);
            turn = defender;
        }

        const auto expectedWinner = sunk[0] == 5 ? PlayerSide::Computer : PlayerSide::Human;
        CHECK(game.phase() == GamePhase::Finished && !game.currentTurn());
        CHECK(game.winner() == expectedWinner);
        CHECK(history <= 199);
        const auto countBefore = game.shotCount();
        CHECK(game.fire(PlayerSide::Human, {0, 0}).outcome == ShotOutcome::BattleNotActive);
        CHECK(game.shotCount() == countBefore);
        acceptedMoves += history;
        if (expectedWinner == PlayerSide::Human) {
            ++humanWins;
        } else {
            ++computerWins;
        }
    }

    CHECK(humanWins + computerWins == gameCount);
    CHECK(humanWins > 0 && computerWins > 0);
    std::cout << "  Varied-layout model games: " << gameCount
              << ", accepted moves: " << acceptedMoves
              << ", injected repeated shots: " << injectedRepeats
              << ", winners H/C: " << humanWins << '/' << computerWins << '\n';
}

} // namespace

/*
 * Register the new tests individually: failures identify a finite problem
 * domain rather than hiding it inside one undifferentiated stress test.
 */
void battleships::tests::runStage05(Runner &runner)
{
    runner.runCase("stage05.all_individual_placements", testIndividualPlacements);
    runner.runCase("stage05.invalid_input_partitions", testInvalidInputPartitions);
    runner.runCase("stage05.all_ordered_placement_pairs", testAllPlacementPairs);
    runner.runCase("stage05.complete_fleet_placement_orders", testFleetPlacementOrders);
    runner.runCase("stage05.all_segment_hit_orders", testAllSinkingOrders);
    runner.runCase("stage05.every_victory_order", testEveryVictoryOrder);
    runner.runCase("stage05.varied_layout_model_games", testVariedFullGames);
}
