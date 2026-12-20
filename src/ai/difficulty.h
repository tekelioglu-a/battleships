#ifndef BATTLESHIPS_DIFFICULTY_H
#define BATTLESHIPS_DIFFICULTY_H

#include "computerstrategy.h"

namespace battleships {

/** @brief User-selectable computer opponent policies. */
enum class Difficulty { Easy, Medium, Hard };

/** @brief Initial selection specified by the Stage 1 requirements. */
inline constexpr Difficulty kDefaultDifficulty = Difficulty::Medium;

/**
 * @brief Resolve a difficulty to a shared immutable strategy implementation.
 * @param difficulty Selected level; invalid values fall back to Easy.
 * @return Non-owning reference to a stateless strategy with static lifetime.
 *
 * The factory does not know game state, seed, GUI or any board geometry.
 */
[[nodiscard]] const ComputerStrategy &strategyFor(Difficulty difficulty);

} // namespace battleships

#endif // BATTLESHIPS_DIFFICULTY_H
