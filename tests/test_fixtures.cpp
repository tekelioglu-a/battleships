#include "test_fixtures.h"

#include <stdexcept>

namespace battleships::tests {

/*
 * Calculate expected coordinates from fixture values rather than invoking
 * production geometry. All fixture offsets are small legal indices.
 */
Coordinate fixtureCoordinate(const FixtureShip &ship, int offset) noexcept
{
    return {ship.origin.row + (ship.orientation == Orientation::Vertical ? offset : 0),
            ship.origin.column + (ship.orientation == Orientation::Horizontal ? offset : 0)};
}

/**
 * @brief Independently determine which fixture ship occupies a square.
 * @param fleet Explicit test layout.
 * @param position Coordinate under test.
 * @return Expected ship slot or nullopt for water.
 *
 * This deliberately does not call the production Ship/Board geometry methods.
 */
std::optional<std::size_t> expectedShip(const Fleet &fleet, Coordinate position)
{
    for (std::size_t i = 0; i < fleet.size(); ++i) {
        const auto &ship = fleet[i];
        for (int offset = 0; offset < ship.length; ++offset) {
            const Coordinate expected = fixtureCoordinate(ship, offset);
            if (expected == position) {
                return i;
            }
        }
    }
    return std::nullopt;
}

/**
 * @brief Deploy a fixture on a standalone board.
 * @param board Board receiving the fleet.
 * @param fleet Known valid fixture.
 */
void deploy(Board &board, const Fleet &fleet)
{
    for (const auto &ship : fleet) {
        CHECK(board.placeShip(ship.type, ship.origin, ship.orientation)
              == PlacementResult::Success);
    }
}

/**
 * @brief Deploy a fixture through the engine's public placement API.
 * @param game Authoritative engine.
 * @param side Fleet owner.
 * @param fleet Known valid fixture.
 */
void deploy(GameEngine &game, PlayerSide side, const Fleet &fleet)
{
    for (const auto &ship : fleet) {
        CHECK(game.placeShip(side, ship.type, ship.origin, ship.orientation)
              == PlacementResult::Success);
    }
}

/**
 * @brief Generate all legal coordinates, grouped water first or ships first.
 * @param fleet Independent known geometry.
 * @param waterFirst Whether to list unfired water before occupied squares.
 * @return Array of all 100 unique coordinates.
 */
std::array<Coordinate, 100> orderedTargets(const Fleet &fleet, bool waterFirst)
{
    std::array<Coordinate, 100> result{};
    std::size_t index = 0;
    for (const bool water : {waterFirst, !waterFirst}) {
        for (int r = 0; r < 10; ++r) {
            for (int c = 0; c < 10; ++c) {
                const Coordinate position{r, c};
                if (expectedShip(fleet, position).has_value() != water) {
                    result[index++] = position;
                }
            }
        }
    }
    CHECK(index == result.size());
    return result;
}

/**
 * @brief Validate announced sunk geometry against the independent fixture.
 * @param report Shot result, expected to be a sinking.
 * @param fixture Expected type, placement and length.
 */
void verifySunk(const ShotReport &report, const FixtureShip &fixture)
{
    CHECK(report.outcome == ShotOutcome::Sunk);
    REQUIRE(report.sunkShip.has_value());
    CHECK(report.sunkShip->type() == fixture.type);
    CHECK(report.sunkShip->origin() == fixture.origin);
    CHECK(report.sunkShip->orientation() == fixture.orientation);
    CHECK(report.sunkShip->length() == fixture.length);

    for (int segment = 0; segment < fixture.length; ++segment) {
        const Coordinate expected = fixtureCoordinate(fixture, segment);
        CHECK(report.sunkShip->coordinateAt(segment) == expected);
    }
}

/*
 * mt19937 has a specified 32-bit output sequence for a fixed seed. Reject the
 * partial high interval before applying modulo, avoiding both biased index
 * selection and standard-library-dependent distribution algorithms.
 */
std::size_t randomIndex(std::mt19937 &rng, std::size_t upperExclusive)
{
    constexpr std::uint64_t range = std::uint64_t{1} << 32U;
    const auto bound = static_cast<std::uint64_t>(upperExclusive);
    if (bound == 0 || bound > range) {
        throw std::invalid_argument("Unsupported test random-index bound");
    }
    const auto limit = range - range % bound;
    std::uint64_t value = 0;
    do {
        value = static_cast<std::uint64_t>(rng());
    } while (value >= limit);
    return static_cast<std::size_t>(value % bound);
}

} // namespace battleships::tests
