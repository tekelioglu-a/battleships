#ifndef BATTLESHIPS_COORDINATE_H
#define BATTLESHIPS_COORDINATE_H

namespace battleships {

// Keep the dimensions in one place so validation, the board view and the
// future GUI all refer to the same board.
inline constexpr int kBoardRows = 10;
inline constexpr int kBoardColumns = 10;

/**
 * @brief A zero-based position on a naval board.
 *
 * A player-facing A1 corresponds to {0, 0}; J10 corresponds to {9, 9}.
 * Signed indices are intentional: negative user input can be rejected before
 * any conversion to an unsigned array index. A default coordinate is invalid.
 */
struct Coordinate
{
    int row = -1;    // Row increases from top to bottom.
    int column = -1; // Column increases from left to right.

    /**
     * @brief Check whether both indices lie inside the board.
     * @return True for a row and column in the respective half-open ranges.
     *
     * No arithmetic on the input indices or array access is performed, so
     * even extreme signed integer inputs can be checked safely.
     */
    [[nodiscard]] constexpr bool isValid() const noexcept
    {
        return row >= 0 && row < kBoardRows
            && column >= 0 && column < kBoardColumns;
    }
};

/**
 * @brief Compare two coordinates by their row and column.
 * @param left First coordinate.
 * @param right Second coordinate.
 * @return True if the two coordinates designate the same position.
 */
[[nodiscard]] constexpr bool operator==(Coordinate left, Coordinate right) noexcept
{
    return left.row == right.row && left.column == right.column;
}

/**
 * @brief Determine whether two coordinates differ.
 * @param left First coordinate.
 * @param right Second coordinate.
 * @return True if either index differs.
 */
[[nodiscard]] constexpr bool operator!=(Coordinate left, Coordinate right) noexcept
{
    return !(left == right); // Reuse equality rather than duplicate its rule.
}

} // namespace battleships

#endif // BATTLESHIPS_COORDINATE_H
