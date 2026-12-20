#include "randomstrategy.h"
#include "test_fixtures.h"

#include <array>
#include <random>

namespace battleships::tests {
namespace {

/**
 * @brief Verify all possible last available squares, all visited states and exhaustion.
 * A mixed prior history must never make a hit, miss or sunk cell eligible.
 */
void testLegalCandidates()
{
    const RandomStrategy random;
    const ComputerStrategy &strategy = random;
    std::mt19937 rng(8128);
    TargetingView view{};
    for (int row = 0; row < 10; ++row) {
        for (int col = 0; col < 10; ++col) {
            constexpr std::array<TargetCellState, 3> visited{
                TargetCellState::Miss, TargetCellState::Hit, TargetCellState::Sunk};
            view.cells[row][col] = visited[(row + col) % 3];
        }
    }
    CHECK(!strategy.selectTarget(view, rng));
    for (int row = 0; row < 10; ++row) {
        for (int col = 0; col < 10; ++col) {
            auto &cell = view.cells[row][col];
            const auto old = cell;
            cell = TargetCellState::Unknown;
            CHECK(strategy.selectTarget(view, rng) == Coordinate{row, col});
            cell = old;
            CHECK(!strategy.selectTarget(view, rng));
        }
    }
    // Each complete targeting sequence is a permutation of all 100 cells.
    for (unsigned seed = 0; seed < 128; ++seed) {
        std::mt19937 a(seed), b(seed);
        TargetingView first{}, second{};
        for (int shot = 0; shot < 100; ++shot) {
            const auto target = strategy.selectTarget(first, a);
            REQUIRE(target && target->isValid());
            CHECK(strategy.selectTarget(second, b) == target);
            CHECK(first.cells[target->row][target->column] == TargetCellState::Unknown);
            // Different previous results with identical unknown masks must
            // produce identical choices: Easy does not pursue adjacent hits.
            first.cells[target->row][target->column] = TargetCellState::Miss;
            second.cells[target->row][target->column] = TargetCellState::Hit;
        }
        CHECK(!strategy.selectTarget(first, a));
        CHECK(!strategy.selectTarget(second, b));
    }
}

/**
 * @brief Play complete games through the real engine, auditing accepted history.
 * Independently seeded placement and targeting streams model both participants.
 */
void testCompleteGames()
{
    const RandomStrategy strategy;
    for (unsigned seed = 0; seed < 64; ++seed) {
        GameEngine game;
        std::mt19937 placement(seed), human(seed + 1000), computer(seed + 2000);
        REQUIRE(game.autoDeployFleet(PlayerSide::Human, placement));
        REQUIRE(game.autoDeployFleet(PlayerSide::Computer, placement));
        REQUIRE(game.startBattle() == StartResult::Started);
        auto attacker = PlayerSide::Human;
        // The human cannot lose before a complete 17-segment sinking.
        std::array<std::array<std::array<bool, 10>, 10>, 2> visited{};
        std::size_t moves = 0;
        while (game.phase() == GamePhase::Battle && moves < GameEngine::kHistoryCapacity) {
            CHECK(game.currentTurn() == attacker);
            CHECK(!game.finalReveal(PlayerSide::Human));
            CHECK(!game.finalReveal(PlayerSide::Computer));
            const auto view = game.targetingView(attacker);
            REQUIRE(view);
            const auto target = strategy.selectTarget(*view, attacker == PlayerSide::Human ? human : computer);
            REQUIRE(target && target->isValid());
            const auto r = target->row;
            const auto c = target->column;
            const auto side = attacker == PlayerSide::Human ? 0U : 1U;
            CHECK(!visited[side][r][c]);
            visited[side][r][c] = true;
            CHECK(view->cells[r][c] == TargetCellState::Unknown);
            const auto other = attacker == PlayerSide::Human ? PlayerSide::Computer : PlayerSide::Human;
            // Out-of-turn attempts cannot consume a legitimate action.
            CHECK(game.fire(other, *target).outcome == ShotOutcome::WrongTurn);
            CHECK(game.shotCount() == moves);
            const auto *defender = game.boardForOwner(other);
            REQUIRE(defender);
            const bool occupied = defender->shipAt(*target) != nullptr;
            const auto result = game.fire(attacker, *target);
            REQUIRE(result.accepted());
            CHECK(occupied == (result.outcome != ShotOutcome::Miss));
            ++moves;
            CHECK(game.shotCount() == moves);
            const auto record = game.historyAt(moves - 1U);
            REQUIRE(record);
            CHECK(record->attacker == attacker && record->target == *target);
            CHECK(record->report.outcome == result.outcome);
            CHECK(game.targetingView(attacker)->cells[r][c] != TargetCellState::Unknown);
            if (defender->remainingShipCount() == 0U) {
                CHECK(game.phase() == GamePhase::Finished && game.winner() == attacker);
            } else {
                CHECK(game.phase() == GamePhase::Battle && game.currentTurn() == other);
            }
            attacker = other;
        }
        REQUIRE(game.phase() == GamePhase::Finished && game.winner());
        CHECK(!game.currentTurn());
        CHECK(game.finalReveal(PlayerSide::Human) == game.boardForOwner(PlayerSide::Human)->cellStates());
        CHECK(game.finalReveal(PlayerSide::Computer) == game.boardForOwner(PlayerSide::Computer)->cellStates());
        CHECK(!game.fire(PlayerSide::Human, {0, 0}).accepted());
        CHECK(!game.fire(PlayerSide::Computer, {0, 0}).accepted());
        CHECK(game.shotCount() == moves);
        game.reset();
        CHECK(game.phase() == GamePhase::Deployment && game.shotCount() == 0U && !game.winner());
    }
}

} // namespace

void runStage08(Runner &runner)
{
    runner.runCase("stage08.legal_random_candidates", testLegalCandidates);
    runner.runCase("stage08.complete_random_games", testCompleteGames);
}

} // namespace battleships::tests
