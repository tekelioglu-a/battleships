#ifndef BATTLESHIPS_SHIP_H
#define BATTLESHIPS_SHIP_H

#include "coordinate.h"
#include "types.h"

#include <optional>

namespace battleships {

/**
 * @brief Geometry of one immutable, legally positioned ship.
 *
 * Type, origin and orientation are sufficient to derive the occupied
 * coordinates. Length is read from the fleet definition, not stored again.
 * A ship does not know about other ships, so the Board enforces uniqueness
 * and overlap restrictions. The Board derives damage and sinking from its
 * incoming shot marks; Ship remains immutable geometry.
 */
class Ship final
{
public:
    /**
     * @brief Construct valid ship geometry without changing any board.
     * @param type Required ship identity.
     * @param origin Starting square (leftmost or topmost).
     * @param orientation Horizontal/rightward or vertical/downward direction.
     * @return A valid Ship, or std::nullopt for invalid identity, direction,
     *         origin or a ship extending outside the board.
     */
    [[nodiscard]] static std::optional<Ship> create(
        ShipType type, Coordinate origin, Orientation orientation) noexcept;

    /**
     * @brief Read the immutable ship identity.
     * @return Type of this ship.
     */
    [[nodiscard]] ShipType type() const noexcept;

    /**
     * @brief Read the required ship length from the shared fleet definition.
     * @return Positive number of occupied squares.
     */
    [[nodiscard]] int length() const noexcept;

    /**
     * @brief Read the first occupied square.
     * @return A valid zero-based starting coordinate.
     */
    [[nodiscard]] Coordinate origin() const noexcept;

    /**
     * @brief Read the direction of the ship's contiguous segment.
     * @return Horizontal or Vertical.
     */
    [[nodiscard]] Orientation orientation() const noexcept;

    /**
     * @brief Compute the coordinate at a given zero-based ship segment.
     * @param segment Index from 0 through length() - 1.
     * @return Valid occupied coordinate, or std::nullopt for an invalid index.
     */
    [[nodiscard]] std::optional<Coordinate> coordinateAt(int segment) const noexcept;

    /**
     * @brief Check whether this ship occupies a particular square.
     * @param coordinate Candidate square; out-of-bounds inputs are rejected.
     * @return True precisely when the coordinate is part of this ship.
     */
    [[nodiscard]] bool occupies(Coordinate coordinate) const noexcept;

private:
    /**
     * @brief Store geometry already checked by the public factory.
     * @param type Valid ship identity.
     * @param origin Valid starting coordinate.
     * @param orientation Valid direction with sufficient space on the board.
     *
     * Private construction prevents callers from bypassing the validation.
     */
    Ship(ShipType type, Coordinate origin, Orientation orientation) noexcept;

    ShipType type_;            // Canonical identity used to derive length.
    Coordinate origin_;        // Canonical first square.
    Orientation orientation_;  // Canonical direction.
};

} // namespace battleships

#endif // BATTLESHIPS_SHIP_H
