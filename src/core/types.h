#ifndef BATTLESHIPS_TYPES_H
#define BATTLESHIPS_TYPES_H

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>

namespace battleships {

/** @brief The five distinct ship identities in the specified fleet. */
enum class ShipType
{
    AircraftCarrier,
    Battleship,
    Cruiser,
    Submarine,
    Destroyer
};

/**
 * @brief Direction in which a ship extends from its origin.
 *
 * Horizontal extends right; Vertical extends down. No diagonal orientation
 * exists. The validation helper also rejects explicitly cast invalid values.
 */
enum class Orientation
{
    Horizontal,
    Vertical
};

/**
 * @brief Placement state of a valid board square in Stage 3.
 *
 * Only water and occupied squares are represented at this stage. The separate
 * combat state (hit, miss and sunk) is intentionally deferred to Stage 4.
 */
enum class CellState
{
    Water,
    Ship
};

/**
 * @brief Outcome of validating or attempting to place a ship.
 *
 * The enum describes why a placement failed without throwing an exception.
 * All unsuccessful placement attempts leave the board unchanged.
 */
enum class PlacementResult
{
    Success,
    InvalidShipType,
    InvalidOrientation,
    AlreadyPlaced,
    OutOfBounds,
    Overlap
};

/** @brief Constant metadata for one ship type in the standard fleet. */
struct ShipDefinition
{
    ShipType type;         // Unique identity, not merely the ship length.
    int length;            // Number of contiguous squares occupied.
    std::string_view name; // English domain description, not a GUI translation.
};

// This table is the single authoritative definition of the fleet.
// Cruiser and Submarine deliberately remain distinct despite equal lengths.
inline constexpr std::array<ShipDefinition, 5> kFleetDefinitions{{
    {ShipType::AircraftCarrier, 5, "Aircraft carrier"},
    {ShipType::Battleship,      4, "Battleship"},
    {ShipType::Cruiser,         3, "Cruiser"},
    {ShipType::Submarine,       3, "Submarine"},
    {ShipType::Destroyer,       2, "Destroyer"}
}};

inline constexpr std::size_t kFleetShipCount = kFleetDefinitions.size();

/**
 * @brief Find the fixed fleet-array slot associated with a ship type.
 * @param type Ship identity to search for.
 * @return Its index, or std::nullopt if the identity is not recognized.
 *
 * Scan the canonical five-entry table rather than relying on an enum's
 * underlying number as an array index. This rejects invalid cast values.
 */
[[nodiscard]] constexpr std::optional<std::size_t> fleetIndex(ShipType type) noexcept
{
    for (std::size_t i = 0; i < kFleetDefinitions.size(); ++i) {
        if (kFleetDefinitions[i].type == type) {
            return i; // The recognized type's unique slot.
        }
    }
    return std::nullopt;
}

/**
 * @brief Obtain the definition of a ship type.
 * @param type Requested ship identity.
 * @return Pointer to immutable fleet metadata, or nullptr for an invalid type.
 */
[[nodiscard]] constexpr const ShipDefinition *shipDefinition(ShipType type) noexcept
{
    const auto index = fleetIndex(type);
    return index ? &kFleetDefinitions[*index] : nullptr;
}

/**
 * @brief Obtain the required length of a particular ship.
 * @param type Requested ship identity.
 * @return Number of occupied squares, or zero for an invalid ship type.
 */
[[nodiscard]] constexpr int shipLength(ShipType type) noexcept
{
    const auto *definition = shipDefinition(type);
    return definition ? definition->length : 0;
}

/**
 * @brief Determine whether an orientation is supported.
 * @param orientation Candidate direction.
 * @return True only for Horizontal or Vertical.
 */
[[nodiscard]] constexpr bool isValidOrientation(Orientation orientation) noexcept
{
    return orientation == Orientation::Horizontal
        || orientation == Orientation::Vertical;
}

/**
 * @brief Sum the lengths of all ships in the standard fleet.
 * @return Number of occupied squares after complete legal deployment.
 *
 * Compute the total from the canonical definitions rather than maintaining
 * an independent numerical constant that could drift out of agreement.
 */
[[nodiscard]] constexpr int fleetOccupiedSquares() noexcept
{
    int total = 0;
    for (const auto &definition : kFleetDefinitions) {
        total += definition.length;
    }
    return total;
}

inline constexpr int kFleetOccupiedSquares = fleetOccupiedSquares();

} // namespace battleships

#endif // BATTLESHIPS_TYPES_H
