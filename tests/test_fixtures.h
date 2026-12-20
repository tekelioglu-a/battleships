#ifndef BATTLESHIPS_TEST_FIXTURES_H
#define BATTLESHIPS_TEST_FIXTURES_H

#include "gameengine.h"
#include "test_support.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <utility>

namespace battleships::tests {

// Deliberately independent from production dimensions/length metadata.
// A mistaken change to production constants must not change test expectations.
inline constexpr std::array<ShipType, 5> expectedTypes{{
    ShipType::AircraftCarrier, ShipType::Battleship, ShipType::Cruiser,
    ShipType::Submarine, ShipType::Destroyer
}};
inline constexpr std::array<int, 5> expectedLengths{{5, 4, 3, 3, 2}};
inline constexpr std::array<Orientation, 2> orientations{{
    Orientation::Horizontal, Orientation::Vertical
}};

/** @brief Independent expected geometry for one fixture ship. */
struct FixtureShip
{
    ShipType type;
    Coordinate origin;
    Orientation orientation;
    int length;
};

using Fleet = std::array<FixtureShip, 5>;

// Original Stage 4 fixtures, including touching ships and separated positions.
inline constexpr Fleet fleetA{{
    {ShipType::AircraftCarrier, {0, 0}, Orientation::Horizontal, 5},
    {ShipType::Battleship,      {0, 5}, Orientation::Horizontal, 4},
    {ShipType::Cruiser,         {1, 0}, Orientation::Horizontal, 3},
    {ShipType::Submarine,       {2, 0}, Orientation::Vertical, 3},
    {ShipType::Destroyer,       {8, 9}, Orientation::Vertical, 2}
}};
inline constexpr Fleet fleetB{{
    {ShipType::AircraftCarrier, {0, 9}, Orientation::Vertical, 5},
    {ShipType::Battleship,      {9, 0}, Orientation::Horizontal, 4},
    {ShipType::Cruiser,         {0, 0}, Orientation::Vertical, 3},
    {ShipType::Submarine,       {5, 5}, Orientation::Horizontal, 3},
    {ShipType::Destroyer,       {8, 8}, Orientation::Vertical, 2}
}};

/**
 * @brief Determine a fixture segment coordinate independently of Ship.
 * @param ship Fixture geometry.
 * @param offset Valid segment index in the fixture.
 * @return Expected coordinate.
 */
[[nodiscard]] Coordinate fixtureCoordinate(const FixtureShip &ship, int offset) noexcept;

/**
 * @brief Independently determine which fixture ship occupies a square.
 * @param fleet Explicit fixture layout.
 * @param position Coordinate under test.
 * @return Expected fleet slot or nullopt for water.
 */
[[nodiscard]] std::optional<std::size_t> expectedShip(
    const Fleet &fleet, Coordinate position);

/**
 * @brief Deploy a fixture on a standalone board via its actual public API.
 * @param board Board receiving the ships.
 * @param fleet Fixture layout.
 */
void deploy(Board &board, const Fleet &fleet);

/**
 * @brief Deploy a fixture through the engine placement API.
 * @param game Authoritative engine.
 * @param side Fleet owner.
 * @param fleet Fixture layout.
 */
void deploy(GameEngine &game, PlayerSide side, const Fleet &fleet);

/**
 * @brief Produce every board coordinate in water-first or ship-first order.
 * @param fleet Expected fleet used to group cells.
 * @param waterFirst True for water first, false for occupied cells first.
 * @return Array of 100 coordinates, each appearing once.
 */
[[nodiscard]] std::array<Coordinate, 100> orderedTargets(const Fleet &fleet, bool waterFirst);

/**
 * @brief Verify that a sinking report announces the expected geometry.
 * @param report Shot result.
 * @param fixture Independently expected sunk ship.
 */
void verifySunk(const ShotReport &report, const FixtureShip &fixture);

/**
 * @brief Choose a reproducible unbiased index from an mt19937 generator.
 * @param rng Engine with explicit seed.
 * @param upperExclusive Exclusive upper bound, between 1 and 2^32.
 * @return Index strictly below upperExclusive.
 *
 * Explicit rejection mapping avoids implementation-specific differences
 * in std::uniform_int_distribution and std::shuffle.
 */
[[nodiscard]] std::size_t randomIndex(std::mt19937 &rng, std::size_t upperExclusive);

/**
 * @brief Perform a deterministic Fisher-Yates shuffle on a small range.
 * @tparam Range Indexable collection with size().
 * @param range Collection to shuffle in-place.
 * @param rng Explicitly seeded random engine.
 *
 * Used only by tests; it is not an application random deployment or AI.
 */
template<class Range>
void deterministicShuffle(Range &range, std::mt19937 &rng)
{
    for (std::size_t remaining = range.size(); remaining > 1; --remaining) {
        const auto selected = randomIndex(rng, remaining);
        using std::swap;
        swap(range[remaining - 1], range[selected]);
    }
}

} // namespace battleships::tests

#endif // BATTLESHIPS_TEST_FIXTURES_H
