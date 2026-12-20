#include "ship.h"

namespace battleships {

/*
 * Build a ship only after all geometry has been checked. Use the remaining
 * room in the board instead of computing an endpoint from unchecked input.
 * This avoids overflow for very large or very small coordinate indices.
 */
std::optional<Ship> Ship::create(
    ShipType type, Coordinate origin, Orientation orientation) noexcept
{
    const int length = shipLength(type);
    if (length == 0 || !origin.isValid() || !isValidOrientation(orientation)) {
        return std::nullopt;
    }

    // The origin is already in range, so these subtractions are safe.
    const int available = orientation == Orientation::Horizontal
        ? kBoardColumns - origin.column
        : kBoardRows - origin.row;

    if (length > available) {
        return std::nullopt; // The ship would cross the right or bottom edge.
    }

    return Ship(type, origin, orientation);
}

/*
 * The constructor is private. Only the checked factory above may create a
 * ship's initial geometry, maintaining the invariant that every ship fits.
 */
Ship::Ship(ShipType type, Coordinate origin, Orientation orientation) noexcept
    : type_(type), origin_(origin), orientation_(orientation)
{
}

/*
 * These accessors expose values, not mutable references, so external code
 * cannot invalidate the ship geometry after construction.
 */
ShipType Ship::type() const noexcept
{
    return type_;
}

/*
 * The canonical fleet table determines length. Keeping it out of Ship
 * prevents a type/length mismatch from being introduced.
 */
int Ship::length() const noexcept
{
    return shipLength(type_);
}

/*
 * Return the validated origin by value rather than a mutable reference.
 * This lets the caller inspect a coordinate without changing ship geometry.
 */
Coordinate Ship::origin() const noexcept
{
    return origin_;
}

/*
 * Return the fixed direction by value. Geometry can only change by replacing
 * an entire Ship with another instance constructed through validation.
 */
Orientation Ship::orientation() const noexcept
{
    return orientation_;
}

/*
 * Derive each occupied coordinate from a checked segment index. Construction
 * proved the entire segment fits, so adding the small index cannot overflow.
 */
std::optional<Coordinate> Ship::coordinateAt(int segment) const noexcept
{
    if (segment < 0 || segment >= length()) {
        return std::nullopt;
    }

    Coordinate position = origin_;
    if (orientation_ == Orientation::Horizontal) {
        position.column += segment; // Extend right without changing the row.
    } else {
        position.row += segment; // Extend down without changing the column.
    }
    return position;
}

/*
 * Test membership using the same coordinate calculation exposed to callers.
 * At most five segments are examined, avoiding duplicated geometric formulas.
 */
bool Ship::occupies(Coordinate coordinate) const noexcept
{
    if (!coordinate.isValid()) {
        return false;
    }

    for (int segment = 0; segment < length(); ++segment) {
        const auto position = coordinateAt(segment);
        if (position && *position == coordinate) {
            return true;
        }
    }

    return false;
}

} // namespace battleships
