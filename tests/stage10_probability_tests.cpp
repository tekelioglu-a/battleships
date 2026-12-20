#include "placementstrategy.h"
#include "fleetdeployment.h"
#include "test_fixtures.h"

#include <algorithm>
#include <numeric>

namespace battleships::tests {
namespace {

/**
 * @brief Count length-L windows within maximal runs of chosen states.
 * @param view Target observations.
 * @param length Hypothetical ship length.
 * @param allowed Predicate on a single public cell.
 * @return Count of all horizontal/vertical windows satisfying the predicate.
 *
 * This run-length combinatorial oracle does not enumerate origins and test
 * segments as the production placement algorithm does. A run of R cells
 * contributes max(0,R-L+1) placements.
 */
template<class Predicate>
int countWindows(const TargetingView &view, int length, Predicate allowed)
{
    int count = 0;
    for (bool vertical : {false, true}) {
        for (int line = 0; line < 10; ++line) {
            int run = 0;
            for (int i = 0; i <= 10; ++i) {
                if (i < 10 && allowed(vertical ? view.cells[i][line] : view.cells[line][i])) {
                    ++run;
                } else {
                    count += std::max(0, run - length + 1);
                    run = 0;
                }
            }
        }
    }
    return count;
}

/**
 * @brief Check the aggregate counts via run decomposition and active policy.
 * @param view Legal or deliberately inconsistent public observation.
 *
 * All compatible windows are Unknown-or-Hit windows minus all-Hit windows.
 * Hit-supporting windows then subtract the all-Unknown windows, so no
 * overlap, unannounced fully-hit hypothetical ship or partial window counts.
 */
void verifyAnalysis(const TargetingView &view)
{
    const PlacementStrategy strategy;
    const auto analysis = strategy.scorePlacements(view);
    int hitPlacements = 0;
    for (std::size_t ship = 0; ship < expectedLengths.size(); ++ship) {
        const int n = expectedLengths[ship];
        int total = 0, supported = 0;
        if (!view.sunkShips[ship]) {
            const int allowed = countWindows(view, n, [](auto s) {
                return s == TargetCellState::Unknown || s == TargetCellState::Hit;
            });
            const int allHit = countWindows(view, n, [](auto s) { return s == TargetCellState::Hit; });
            const int allUnknown = countWindows(view, n, [](auto s) { return s == TargetCellState::Unknown; });
            total = allowed - allHit;
            supported = total - allUnknown;
        }
        CHECK(analysis.compatiblePlacements[ship] == total);
        CHECK(analysis.hitSupportingPlacements[ship] == supported);
        hitPlacements += supported;
    }
    CHECK(analysis.usesHitSupport() == (hitPlacements > 0));
    const auto &active = analysis.activeScores();
    CHECK(active == (hitPlacements > 0 ? analysis.followingHit : analysis.all));

    int maximum = 0;
    int candidates = 0;
    for (int row = 0; row < 10; ++row) {
        for (int col = 0; col < 10; ++col) {
            const int all = analysis.all[row][col];
            const int hit = analysis.followingHit[row][col];
            CHECK(all >= 0 && hit >= 0 && hit <= all);
            if (view.cells[row][col] == TargetCellState::Unknown) {
                ++candidates;
                maximum = std::max(maximum, active[row][col]);
            } else {
                CHECK(all == 0 && hit == 0);
            }
        }
    }
    // Verify the actual Hard decision against the publicly displayed map.
    // Reproducing with an identical seed also proves analysis consumes no RNG.
    std::mt19937 rng(1091), independent(1091);
    const auto chosen = strategy.selectTarget(view, rng);
    const auto expected = selectBestTarget(view, active, independent);
    CHECK(chosen == expected);
    if (candidates == 0) {
        CHECK(!chosen);
    } else {
        REQUIRE(chosen && chosen->isValid());
        CHECK(view.cells[chosen->row][chosen->column] == TargetCellState::Unknown);
        CHECK(active[chosen->row][chosen->column] == maximum);
    }
}

/**
 * @brief Verify exact initial counts, a corner hit/miss, and fallback semantics.
 */
void testKnownCounts()
{
    const PlacementStrategy strategy;
    TargetingView view{};
    auto analysis = strategy.scorePlacements(view);
    CHECK(analysis.compatiblePlacements == std::array<int, 5>{120, 140, 160, 160, 180});
    CHECK(analysis.hitSupportingPlacements == std::array<int, 5>{});
    CHECK(analysis.all[0][0] == 10);
    CHECK(analysis.all[4][4] == 34);
    int sum = 0;
    for (const auto &row : analysis.all) {
        sum += std::accumulate(row.begin(), row.end(), 0);
    }
    CHECK(sum == 2480); // Each placement contributes its ship length.
    verifyAnalysis(view);
    view.cells[0][0] = TargetCellState::Miss;
    analysis = strategy.scorePlacements(view);
    CHECK(std::accumulate(analysis.compatiblePlacements.begin(), analysis.compatiblePlacements.end(), 0) == 750);
    CHECK(analysis.all[0][0] == 0);
    verifyAnalysis(view);
    view.cells[0][0] = TargetCellState::Hit;
    analysis = strategy.scorePlacements(view);
    CHECK(analysis.hitSupportingPlacements == std::array<int, 5>{2,2,2,2,2});
    CHECK(analysis.followingHit[0][1] == 5 && analysis.followingHit[1][0] == 5);
    CHECK(analysis.usesHitSupport());
    verifyAnalysis(view);

    // No compatible window but one remaining target: legal zero-score fallback.
    for (auto &row : view.cells) {
        row.fill(TargetCellState::Miss);
    }
    view.cells[9][9] = TargetCellState::Unknown;
    verifyAnalysis(view);
    std::mt19937 rng(10);
    CHECK(strategy.selectTarget(view, rng) == Coordinate{9,9});
    view.cells[9][9] = TargetCellState::Hit;
    verifyAnalysis(view);
    CHECK(!strategy.selectTarget(view, rng));
}

/**
 * @brief Exhaust every ternary pattern for a six-cell run on both axes.
 * Boundaries and blocked runs exercise exact combinatorial counting rather
 * than relying only on random live layout samples.
 */
void testRunEnumeration()
{
    constexpr std::array<TargetCellState,3> states{
        TargetCellState::Unknown, TargetCellState::Hit, TargetCellState::Miss};
    for (bool vertical : {false,true}) {
        for (int pattern = 0; pattern < 729; ++pattern) { // 3^6
            TargetingView view{};
            for (auto &row : view.cells) {
                row.fill(TargetCellState::Miss);
            }
            int digits = pattern;
            for (int i = 0; i < 6; ++i) {
                const auto state = states[digits % 3];
                digits /= 3;
                if (vertical) {
                    view.cells[i + 2][4] = state;
                } else {
                    view.cells[4][i + 2] = state;
                }
            }
            verifyAnalysis(view);
        }
    }
}

/**
 * @brief Exercise actual hit, miss and sinking transitions across seeded games.
 * Verify that sunk identities cease contributing, including distinct
 * equal-length cruiser/submarine slots, while still finding legal targets.
 */
void testLiveAnalysis()
{
    for (unsigned seed = 0; seed < 32; ++seed) {
        std::mt19937 placement(10000 + seed), targeting(10100 + seed);
        auto board = generateRandomFleet(placement);
        REQUIRE(board);
        const PlacementStrategy strategy;
        int shots = 0;
        while (!board->allShipsSunk() && shots < 100) {
            const auto view = board->targetingView();
            verifyAnalysis(view);
            const auto p = strategy.selectTarget(view, targeting);
            REQUIRE(p && p->isValid());
            REQUIRE(board->receiveShot(*p).accepted());
            ++shots;
        }
        REQUIRE(board->allShipsSunk());
        const auto end = board->targetingView();
        verifyAnalysis(end);
        const auto analysis = strategy.scorePlacements(end);
        CHECK(analysis.compatiblePlacements == std::array<int,5>{});
        CHECK(analysis.hitSupportingPlacements == std::array<int,5>{});
    }
}

} // namespace

void runStage10(Runner &runner)
{
    runner.runCase("stage10.exact_counts", testKnownCounts);
    runner.runCase("stage10.exhaustive_runs", testRunEnumeration);
    runner.runCase("stage10.live_analysis", testLiveAnalysis);
}

} // namespace battleships::tests
