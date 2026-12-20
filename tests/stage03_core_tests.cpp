#include "board.h"

#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {

using namespace battleships;

// Independent expected values make regression tests detect accidental
// changes to the canonical production fleet definitions and dimensions.
constexpr std::array<ShipType, 5> expectedTypes{{
    ShipType::AircraftCarrier, ShipType::Battleship, ShipType::Cruiser,
    ShipType::Submarine, ShipType::Destroyer
}};
constexpr std::array<int, 5> expectedLengths{{5, 4, 3, 3, 2}};
constexpr std::array<Orientation, 2> orientations{{
    Orientation::Horizontal, Orientation::Vertical
}};

std::size_t checks = 0;
std::size_t failures = 0;

/**
 * @brief Record a test assertion regardless of Debug or Release configuration.
 * @param condition Expression result.
 * @param expression Description of the expression being checked.
 * @param line Source line for a useful failure diagnostic.
 *
 * Unlike assert(), this remains active when NDEBUG is defined.
 */
void check(bool condition, std::string_view expression, int line)
{
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL line " << line << ": " << expression << '\n';
    }
}

// A variadic macro accommodates expressions containing braced coordinates.
#define CHECK(...) check(static_cast<bool>((__VA_ARGS__)), #__VA_ARGS__, __LINE__)

/**
 * @brief Verify dimensions, coordinate bounds and canonical fleet metadata.
 *
 * Exhaust all positions immediately inside and outside the board, as well as
 * extreme integer inputs and invalid explicitly cast enumeration values.
 */
void testCoordinateAndTypes()
{
    CHECK(kBoardRows == 10);
    CHECK(kBoardColumns == 10);
    CHECK(kFleetShipCount == 5);
    CHECK(kFleetOccupiedSquares == 17);
    CHECK(!Coordinate{}.isValid());

    for (int row = -1; row <= 10; ++row) {
        for (int column = -1; column <= 10; ++column) {
            const bool expected = row >= 0 && row < 10 && column >= 0 && column < 10;
            CHECK(Coordinate{row, column}.isValid() == expected);
        }
    }

    const int minimum = std::numeric_limits<int>::min();
    const int maximum = std::numeric_limits<int>::max();
    CHECK(!Coordinate{minimum, 0}.isValid());
    CHECK(!Coordinate{0, maximum}.isValid());
    CHECK(!Coordinate{maximum, minimum}.isValid());
    CHECK(Coordinate{0, 0} == Coordinate{0, 0});
    CHECK(Coordinate{0, 0} != Coordinate{0, 1});
    CHECK(Coordinate{0, 0} != Coordinate{1, 0});

    for (std::size_t i = 0; i < expectedTypes.size(); ++i) {
        const auto type = expectedTypes[i];
        const auto *definition = shipDefinition(type);
        CHECK(definition != nullptr);
        if (definition) {
            CHECK(definition->type == type);
            CHECK(!definition->name.empty());
        }
        CHECK(fleetIndex(type) == std::optional<std::size_t>(i));
        CHECK(shipLength(type) == expectedLengths[i]);
    }

    const auto invalidType = static_cast<ShipType>(999);
    CHECK(!fleetIndex(invalidType));
    CHECK(shipDefinition(invalidType) == nullptr);
    CHECK(shipLength(invalidType) == 0);
    CHECK(isValidOrientation(Orientation::Horizontal));
    CHECK(isValidOrientation(Orientation::Vertical));
    CHECK(!isValidOrientation(static_cast<Orientation>(-1)));
}

/**
 * @brief Exhaustively compare factory results against independent geometry.
 *
 * For every fleet type, direction and nearby coordinate, verify validity,
 * every occupied segment, the attributes and rejection of invalid indices.
 * Expected lengths and board limits come from the test fixtures.
 */
void testShipGeometry()
{
    for (std::size_t i = 0; i < expectedTypes.size(); ++i) {
        const auto type = expectedTypes[i];
        const int length = expectedLengths[i];

        for (const auto direction : orientations) {
            for (int row = -1; row <= 10; ++row) {
                for (int column = -1; column <= 10; ++column) {
                    const Coordinate origin{row, column};
                    const bool horizontal = direction == Orientation::Horizontal;
                    const bool inside = row >= 0 && row < 10
                        && column >= 0 && column < 10;
                    const bool fits = inside && (horizontal
                        ? column + length <= 10 : row + length <= 10);

                    const auto ship = Ship::create(type, origin, direction);
                    CHECK(ship.has_value() == fits);
                    if (!ship) {
                        continue; // A rejected factory contains no object to inspect.
                    }

                    CHECK(ship->type() == type);
                    CHECK(ship->length() == length);
                    CHECK(ship->origin() == origin);
                    CHECK(ship->orientation() == direction);
                    for (int segment = 0; segment < length; ++segment) {
                        const Coordinate expected{
                            row + (horizontal ? 0 : segment),
                            column + (horizontal ? segment : 0)
                        };
                        CHECK(ship->coordinateAt(segment) == expected);
                        CHECK(ship->occupies(expected));
                    }
                    CHECK(!ship->coordinateAt(-1));
                    CHECK(!ship->coordinateAt(length));
                    CHECK(!ship->coordinateAt(std::numeric_limits<int>::max()));
                    CHECK(!ship->occupies(Coordinate{-1, 0}));

                    // Independently verify all 100 possible membership queries.
                    for (int r = 0; r < 10; ++r) {
                        for (int c = 0; c < 10; ++c) {
                            const bool member = horizontal
                                ? r == row && c >= column && c < column + length
                                : c == column && r >= row && r < row + length;
                            CHECK(ship->occupies(Coordinate{r, c}) == member);
                        }
                    }
                }
            }
        }
    }

    CHECK(!Ship::create(static_cast<ShipType>(99), {0, 0}, Orientation::Horizontal));
    CHECK(!Ship::create(ShipType::Destroyer, {0, 0}, static_cast<Orientation>(99)));
    CHECK(!Ship::create(ShipType::Destroyer,
                        {std::numeric_limits<int>::max(), 0}, Orientation::Vertical));
    CHECK(!Ship::create(ShipType::Destroyer,
                        {0, std::numeric_limits<int>::min()}, Orientation::Horizontal));
}

/**
 * @brief Verify an empty board, invalid input and non-mutating validation.
 *
 * All failed placements must preserve the complete board snapshot, including
 * counts and ship presence. Preview must not deploy even a valid ship.
 */
void testEmptyAndRejectedPlacements()
{
    Board board;
    const auto empty = board.cellStates();
    CHECK(board.deployedShipCount() == 0);
    CHECK(board.occupiedSquareCount() == 0);
    CHECK(!board.isFleetComplete());

    for (const auto &row : empty) {
        for (const auto cell : row) {
            CHECK(cell == CellState::Water);
        }
    }

    CHECK(board.cellState({0, 0}) == CellState::Water);
    CHECK(!board.cellState({-1, 0}));
    CHECK(!board.cellState({0, 10}));
    CHECK(board.shipAt({0, 0}) == nullptr);
    CHECK(board.shipAt({10, 0}) == nullptr);
    CHECK(board.shipOfType(ShipType::AircraftCarrier) == nullptr);
    CHECK(board.shipOfType(static_cast<ShipType>(100)) == nullptr);

    CHECK(board.canPlaceShip(ShipType::AircraftCarrier, {0, 0}, Orientation::Horizontal)
          == PlacementResult::Success);
    CHECK(board.cellStates() == empty); // A successful preview is read-only.

    CHECK(board.placeShip(static_cast<ShipType>(99), {0, 0}, Orientation::Horizontal)
          == PlacementResult::InvalidShipType);
    CHECK(board.placeShip(ShipType::Cruiser, {0, 0}, static_cast<Orientation>(99))
          == PlacementResult::InvalidOrientation);
    CHECK(board.placeShip(ShipType::Battleship, {0, 7}, Orientation::Horizontal)
          == PlacementResult::OutOfBounds);
    CHECK(board.placeShip(ShipType::Battleship, {7, 0}, Orientation::Vertical)
          == PlacementResult::OutOfBounds);
    CHECK(board.placeShip(ShipType::Destroyer, {-1, 0}, Orientation::Horizontal)
          == PlacementResult::OutOfBounds);
    CHECK(board.placeShip(ShipType::Destroyer, {9, 9}, Orientation::Vertical)
          == PlacementResult::OutOfBounds);
    CHECK(board.placeShip(ShipType::Destroyer,
                          {std::numeric_limits<int>::max(), 0}, Orientation::Vertical)
          == PlacementResult::OutOfBounds);
    CHECK(board.deployedShipCount() == 0);
    CHECK(board.occupiedSquareCount() == 0);
    CHECK(board.cellStates() == empty);
}

/**
 * @brief Exhaust all candidate placements against a known occupied segment.
 *
 * Use an independent collision oracle for a horizontal carrier at row 3,
 * columns 2 through 6. Check preview and insertion on fresh copies so no
 * candidate can accidentally affect another test.
 */
void testOverlapAndAtomicity()
{
    Board initial;
    CHECK(initial.placeShip(ShipType::AircraftCarrier, {3, 2}, Orientation::Horizontal)
          == PlacementResult::Success);
    const auto original = initial.cellStates();

    for (std::size_t i = 1; i < expectedTypes.size(); ++i) {
        const auto type = expectedTypes[i];
        const int length = expectedLengths[i];

        for (const auto orientation : orientations) {
            for (int row = 0; row < 10; ++row) {
                for (int column = 0; column < 10; ++column) {
                    const bool horizontal = orientation == Orientation::Horizontal;
                    const bool fits = horizontal ? column + length <= 10 : row + length <= 10;
                    bool intersects = false;

                    // Calculate intersection independently of Ship::occupies.
                    for (int segment = 0; segment < length; ++segment) {
                        const int r = row + (horizontal ? 0 : segment);
                        const int c = column + (horizontal ? segment : 0);
                        intersects = intersects || (r == 3 && c >= 2 && c <= 6);
                    }

                    const auto expected = !fits ? PlacementResult::OutOfBounds
                        : (intersects ? PlacementResult::Overlap : PlacementResult::Success);
                    Board board = initial; // Verify independent value semantics.
                    const Coordinate origin{row, column};
                    CHECK(board.canPlaceShip(type, origin, orientation) == expected);
                    CHECK(board.cellStates() == original);
                    CHECK(board.placeShip(type, origin, orientation) == expected);

                    if (expected == PlacementResult::Success) {
                        CHECK(board.deployedShipCount() == 2);
                        CHECK(board.occupiedSquareCount() == 5 + length);
                        CHECK(board.shipAt(origin) != nullptr);
                    } else {
                        CHECK(board.deployedShipCount() == 1);
                        CHECK(board.occupiedSquareCount() == 5);
                        CHECK(board.cellStates() == original);
                        CHECK(board.shipOfType(type) == nullptr);
                    }
                    CHECK(initial.cellStates() == original);
                }
            }
        }
    }

    // Check precedence and atomicity when the same identity is requested twice.
    CHECK(initial.placeShip(ShipType::AircraftCarrier, {8, 0}, Orientation::Horizontal)
          == PlacementResult::AlreadyPlaced);
    CHECK(initial.canPlaceShip(ShipType::AircraftCarrier, {-1, 0}, Orientation::Horizontal)
          == PlacementResult::AlreadyPlaced);
    CHECK(initial.cellStates() == original);
}

/**
 * @brief Complete a fleet containing touching ships and verify derived views.
 *
 * Side-to-side, end-to-end and diagonal contact must be accepted, even for
 * identically sized but distinct Cruiser and Submarine identities.
 */
void testFullFleetAndCopy()
{
    Board board;

    CHECK(board.placeShip(ShipType::AircraftCarrier, {0, 0}, Orientation::Horizontal)
          == PlacementResult::Success);
    CHECK(board.placeShip(ShipType::Battleship, {0, 5}, Orientation::Horizontal)
          == PlacementResult::Success); // End-to-end contact with carrier.
    CHECK(board.placeShip(ShipType::Cruiser, {1, 0}, Orientation::Horizontal)
          == PlacementResult::Success); // Side-to-side contact with carrier.
    CHECK(board.placeShip(ShipType::Submarine, {2, 3}, Orientation::Horizontal)
          == PlacementResult::Success); // Diagonal contact with cruiser.
    CHECK(!board.isFleetComplete());
    CHECK(board.placeShip(ShipType::Destroyer, {8, 9}, Orientation::Vertical)
          == PlacementResult::Success); // Includes the exact J10 boundary.

    CHECK(board.isFleetComplete());
    CHECK(board.deployedShipCount() == 5);
    CHECK(board.occupiedSquareCount() == 17);
    CHECK(board.shipOfType(ShipType::Cruiser) != nullptr);
    CHECK(board.shipOfType(ShipType::Submarine) != nullptr);
    CHECK(board.shipOfType(ShipType::Cruiser) != board.shipOfType(ShipType::Submarine));

    const auto *last = board.shipAt({9, 9});
    CHECK(last != nullptr);
    if (last) {
        CHECK(last->type() == ShipType::Destroyer);
    }

    auto snapshot = board.cellStates();
    int occupied = 0;
    for (std::size_t r = 0; r < snapshot.size(); ++r) {
        for (std::size_t c = 0; c < snapshot[r].size(); ++c) {
            const Coordinate coordinate{static_cast<int>(r), static_cast<int>(c)};
            const auto state = board.cellState(coordinate);
            CHECK(state == snapshot[r][c]);
            if (snapshot[r][c] == CellState::Ship) {
                ++occupied;
                CHECK(board.shipAt(coordinate) != nullptr);
            } else {
                CHECK(board.shipAt(coordinate) == nullptr);
            }
        }
    }
    CHECK(occupied == 17);

    snapshot[0][0] = CellState::Water;
    CHECK(board.cellState({0, 0}) == CellState::Ship); // Snapshot is a copy.

    Board second = board;
    second.clear();
    CHECK(!second.isFleetComplete());
    CHECK(second.occupiedSquareCount() == 0);
    CHECK(board.isFleetComplete()); // Other board remains unaffected.

    board.clear();
    board.clear(); // Reset is safe even on an already empty board.
    CHECK(board.deployedShipCount() == 0);
    CHECK(board.occupiedSquareCount() == 0);
    CHECK(board.shipOfType(ShipType::Destroyer) == nullptr);
    CHECK(board.cellState({9, 9}) == CellState::Water);
    CHECK(board.placeShip(ShipType::Destroyer, {0, 0}, Orientation::Vertical)
          == PlacementResult::Success);
}

} // namespace

/**
 * @brief Run all five placement-related test groups and report outcomes.
 * @return EXIT_SUCCESS when every assertion passes; otherwise EXIT_FAILURE.
 *
 * This executable contains no Qt, GUI or operating-system-specific code.
 */
int main()
{
    testCoordinateAndTypes();
    testShipGeometry();
    testEmptyAndRejectedPlacements();
    testOverlapAndAtomicity();
    testFullFleetAndCopy();

    std::cout << "Stage 3 core: " << checks << " checks, "
              << failures << " failures\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
