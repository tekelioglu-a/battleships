#include "difficulty.h"
#include "fleetdeployment.h"
#include "hunttargetstrategy.h"
#include "placementstrategy.h"
#include "test_fixtures.h"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>

namespace battleships::tests {
namespace {

using Clock = std::chrono::steady_clock;
constexpr std::array<Difficulty, 3> levels{Difficulty::Easy, Difficulty::Medium, Difficulty::Hard};
constexpr std::array<const char *, 3> names{"Easy", "Medium", "Hard"};

/**
 * @brief Check each level on exhausted and every sole-candidate observation.
 * Also check reproducible complete selections on identical public information
 * even if the test-owned hidden arrangements are completely different.
 */
void testLegalTargets()
{
    Board a, b;
    deploy(a, fleetA);
    deploy(b, fleetB);
    for (const auto level : levels) {
        const auto &strategy = strategyFor(level);
        std::mt19937 rng(909), other(909);
        CHECK(strategy.selectTarget(a.targetingView(), rng)
              == strategy.selectTarget(b.targetingView(), other));
        TargetingView view{};
        for (auto &row : view.cells) {
            row.fill(TargetCellState::Miss);
        }
        CHECK(!strategy.selectTarget(view, rng));
        for (int r = 0; r < 10; ++r) {
            for (int c = 0; c < 10; ++c) {
                view.cells[r][c] = TargetCellState::Unknown;
                CHECK(strategy.selectTarget(view, rng) == Coordinate{r,c});
                view.cells[r][c] = TargetCellState::Miss;
            }
        }
        // No repeat even on contradictory synthetic observations, where
        // every strategy must still return a legal candidate or exhaustion.
        for (unsigned seed = 0; seed < 16; ++seed) {
            TargetingView first{}, second{};
            std::mt19937 x(seed), y(seed);
            for (int i = 0; i < 100; ++i) {
                const auto p = strategy.selectTarget(first, x);
                REQUIRE(p && p->isValid());
                CHECK(first.cells[p->row][p->column] == TargetCellState::Unknown);
                CHECK(p == strategy.selectTarget(second, y));
                const auto state = i % 3 == 0 ? TargetCellState::Hit
                    : i % 3 == 1 ? TargetCellState::Miss : TargetCellState::Sunk;
                first.cells[p->row][p->column] = state;
                second.cells[p->row][p->column] = state;
            }
            CHECK(!strategy.selectTarget(first, x));
        }
    }
}

/**
 * @brief Verify Medium hunt, targeting, orientation, blocked-run fallback,
 * and the distinction between unresolved hits and confirmed sunk cells.
 */
void testMedium()
{
    HuntTargetStrategy strategy;
    for (unsigned seed = 0; seed < 64; ++seed) {
        std::mt19937 rng(seed);
        TargetingView view{};
        auto p = strategy.selectTarget(view, rng);
        REQUIRE(p);
        CHECK((p->row + p->column) % 2 == 0);
        view.cells[0][0] = TargetCellState::Hit;
        p = strategy.selectTarget(view, rng);
        CHECK(p == Coordinate{0,1} || p == Coordinate{1,0});
        view.cells[0][1] = TargetCellState::Hit;
        CHECK(strategy.selectTarget(view, rng) == Coordinate{0,2});
        // Two adjacent hits could belong to touching ships. Once the inferred
        // axis is blocked, orthogonal neighbours remain eligible.
        view.cells[0][2] = TargetCellState::Miss;
        p = strategy.selectTarget(view, rng);
        CHECK(p == Coordinate{1,0} || p == Coordinate{1,1});
        view.cells[1][0] = TargetCellState::Miss;
        CHECK(strategy.selectTarget(view, rng) == Coordinate{1,1});
        // A sunk ship is no longer a target, but its neighbour may be another ship.
        view.cells[0][0] = view.cells[0][1] = TargetCellState::Sunk;
        p = strategy.selectTarget(view, rng);
        REQUIRE(p);
        CHECK((p->row + p->column) % 2 == 0);
        // Vertical pair on a boundary and bridge between two collinear hits.
        view = {};
        view.cells[8][9] = view.cells[9][9] = TargetCellState::Hit;
        CHECK(strategy.selectTarget(view, rng) == Coordinate{7,9});
        view = {};
        view.cells[5][4] = view.cells[5][6] = TargetCellState::Hit;
        CHECK(strategy.selectTarget(view, rng) == Coordinate{5,5});
    }
}

/**
 * @brief Independently count placements covering one specific unshot square.
 * @param view Public information.
 * @param candidate Square being scored.
 * @return Total coverage and coverage that intersects at least one live hit.
 *
 * Unlike the production origin-first traversal, enumerate segment offsets
 * relative to this candidate, with independent fixed fleet length metadata.
 */
std::pair<int,int> referenceCounts(const TargetingView &view, Coordinate candidate)
{
    if (view.cells[candidate.row][candidate.column] != TargetCellState::Unknown) {
        return {0,0};
    }
    int total = 0, hits = 0;
    for (std::size_t ship = 0; ship < expectedLengths.size(); ++ship) {
        if (view.sunkShips[ship]) {
            continue;
        }
        const int n = expectedLengths[ship];
        for (bool vertical : {false, true}) {
            for (int offset = 0; offset < n; ++offset) {
                bool valid = true, containsHit = false;
                for (int segment = 0; segment < n; ++segment) {
                    const int row = candidate.row + (vertical ? segment - offset : 0);
                    const int col = candidate.column + (vertical ? 0 : segment - offset);
                    if (row < 0 || row >= 10 || col < 0 || col >= 10) {
                        valid = false;
                        break;
                    }
                    const auto state = view.cells[row][col];
                    if (state != TargetCellState::Unknown && state != TargetCellState::Hit) {
                        valid = false;
                        break;
                    }
                    containsHit = containsHit || state == TargetCellState::Hit;
                }
                if (valid) {
                    ++total;
                    if (containsHit) {
                        ++hits;
                    }
                }
            }
        }
    }
    return {total,hits};
}

/**
 * @brief Compare all Hard score cells and its selected maximum to an oracle.
 * @param view A real or constructed public observation.
 */
void verifyScores(const TargetingView &view)
{
    PlacementStrategy strategy;
    const auto scores = strategy.scorePlacements(view);
    int maximum = 0, hitMaximum = 0;
    for (int row = 0; row < 10; ++row) {
        for (int col = 0; col < 10; ++col) {
            const auto [total, hits] = referenceCounts(view, {row,col});
            CHECK(scores.all[row][col] == total);
            CHECK(scores.followingHit[row][col] == hits);
            maximum = std::max(maximum, total);
            hitMaximum = std::max(hitMaximum, hits);
        }
    }
    std::mt19937 rng(91);
    const auto target = strategy.selectTarget(view, rng);
    if (target) {
        REQUIRE(target->isValid());
        CHECK(view.cells[target->row][target->column] == TargetCellState::Unknown);
        CHECK(hitMaximum > 0
            ? scores.followingHit[target->row][target->column] == hitMaximum
            : scores.all[target->row][target->column] == maximum);
    } else {
        for (const auto &row : view.cells) {
            CHECK(std::none_of(row.begin(), row.end(), [](auto state) {
                return state == TargetCellState::Unknown;
            }));
        }
    }
}

/**
 * @brief Check analytic counts, equal-length identities, touching ships,
 * edge/miss exclusion, and many actual public observations across games.
 */
void testHard()
{
    PlacementStrategy strategy;
    TargetingView view{};
    const auto initial = strategy.scorePlacements(view);
    CHECK(initial.all[0][0] == 10); // Each of five identities: two corner placements.
    CHECK(initial.all[4][4] == 34); // At center: two axes times 17 total segments.
    CHECK(initial.followingHit[4][4] == 0);
    verifyScores(view);
    view.cells[0][0] = TargetCellState::Hit;
    view.cells[0][1] = TargetCellState::Miss;
    CHECK(strategy.scorePlacements(view).followingHit[1][0] == 5);
    CHECK(strategy.scorePlacements(view).followingHit[0][2] == 0);
    verifyScores(view);

    // Cruiser sank; the equal-length submarine must still contribute points.
    Board real;
    deploy(real, fleetA);
    for (int col = 0; col < 3; ++col) {
        REQUIRE(real.receiveShot({1,col}).accepted());
    }
    const auto sunkView = real.targetingView();
    CHECK(sunkView.sunkShips[2] && !sunkView.sunkShips[3]);
    CHECK(strategy.scorePlacements(sunkView).all[0][0] > 0); // touching carrier possible
    verifyScores(sunkView);
    TargetingView both = sunkView;
    both.sunkShips[3] = Ship::create(ShipType::Submarine, {2,0}, Orientation::Vertical);
    // Isolate the contribution of one equal-length identity with fixed cells.
    CHECK(strategy.scorePlacements(sunkView).all[5][5] - strategy.scorePlacements(both).all[5][5] == 6);
    verifyScores(both);
    // Verify every score after several snapshots of varied, fully legal games.
    for (unsigned seed = 0; seed < 16; ++seed) {
        std::mt19937 deployment(seed + 9000), rng(seed + 9100);
        auto board = generateRandomFleet(deployment);
        REQUIRE(board);
        int shots = 0;
        while (!board->allShipsSunk() && shots < 100) {
            const auto current = board->targetingView();
            if (shots % 7 == 0) {
                verifyScores(current);
            }
            const auto p = strategy.selectTarget(current, rng);
            REQUIRE(p && p->isValid());
            REQUIRE(board->receiveShot(*p).accepted());
            ++shots;
        }
        CHECK(board->allShipsSunk());
        verifyScores(board->targetingView());
    }
}

/** @brief Aggregate observed selection latency and targeting work. */
struct Timing
{
    std::size_t decisions = 0;
    double sumUs = 0;
    double maxUs = 0;

    /**
     * @brief Record elapsed computation time only (no UI or board creation).
     * @param start Time immediately before the strategy call.
     */
    void record(Clock::time_point start)
    {
        const double elapsed = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
        ++decisions;
        sumUs += elapsed;
        maxUs = std::max(maxUs, elapsed);
    }
};

/**
 * @brief Evaluate each policy on copies of the same 128 legal random fleets.
 * Report observed means and latency without assuming harder always wins.
 */
void testIdenticalFleets()
{
    constexpr unsigned trials = 128;
    std::array<Timing,3> timings{};
    std::array<unsigned,3> shots{};
    for (unsigned seed = 0; seed < trials; ++seed) {
        std::mt19937 layout(seed + 9200);
        const auto original = generateRandomFleet(layout);
        REQUIRE(original);
        for (std::size_t i = 0; i < levels.size(); ++i) {
            Board board = *original;
            const auto &strategy = strategyFor(levels[i]);
            std::mt19937 rng(seed + 9300);
            unsigned fired = 0;
            while (!board.allShipsSunk() && fired < 100U) {
                const auto view = board.targetingView();
                const auto start = Clock::now();
                const auto p = strategy.selectTarget(view, rng);
                timings[i].record(start);
                REQUIRE(p && p->isValid());
                CHECK(view.cells[p->row][p->column] == TargetCellState::Unknown);
                REQUIRE(board.receiveShot(*p).accepted());
                ++fired;
            }
            REQUIRE(board.allShipsSunk());
            CHECK(fired >= 17 && fired <= 100);
            shots[i] += fired;
        }
    }
    for (std::size_t i = 0; i < levels.size(); ++i) {
        std::cout << std::fixed << std::setprecision(2) << "[AI benchmark] " << names[i]
                  << ": " << trials << " identical target fleets, mean shots="
                  << static_cast<double>(shots[i]) / trials
                  << ", mean decision us=" << timings[i].sumUs / timings[i].decisions
                  << ", max decision us=" << timings[i].maxUs << '\n';
    }
}

/**
 * @brief Play balanced strategy pairings through the actual GameEngine.
 * For every seed swap strategy sides while keeping the same two fleet layouts.
 * Record winner, winning shot count and measured policy time.
 */
void testBalancedGames()
{
    constexpr unsigned pairs = 32;
    for (std::size_t a = 0; a < levels.size(); ++a) {
        for (std::size_t b = a + 1; b < levels.size(); ++b) {
            std::array<unsigned,3> wins{}, winningShots{};
            std::array<Timing,3> times{};
            for (unsigned seed = 0; seed < pairs; ++seed) {
                for (bool swap : {false,true}) {
                    GameEngine game;
                    std::mt19937 layout(seed + 9400);
                    REQUIRE(game.autoDeployFleet(PlayerSide::Human, layout));
                    REQUIRE(game.autoDeployFleet(PlayerSide::Computer, layout));
                    REQUIRE(game.startBattle() == StartResult::Started);
                    const std::array<std::size_t,2> player{{swap ? b : a, swap ? a : b}};
                    std::array<std::mt19937,2> rng{{std::mt19937(seed + 9500), std::mt19937(seed + 9600)}};
                    unsigned moves = 0;
                    std::array<unsigned,2> sideShots{};
                    while (game.phase() == GamePhase::Battle && moves < 200U) {
                        const auto side = game.currentTurn();
                        REQUIRE(side);
                        const std::size_t index = *side == PlayerSide::Human ? 0U : 1U;
                        const auto view = game.targetingView(*side);
                        REQUIRE(view);
                        const auto start = Clock::now();
                        const auto p = strategyFor(levels[player[index]]).selectTarget(*view, rng[index]);
                        times[player[index]].record(start);
                        REQUIRE(p && p->isValid());
                        CHECK(view->cells[p->row][p->column] == TargetCellState::Unknown);
                        REQUIRE(game.fire(*side, *p).accepted());
                        ++moves;
                        ++sideShots[index];
                        CHECK(game.shotCount() == moves);
                    }
                    REQUIRE(game.phase() == GamePhase::Finished && game.winner());
                    const std::size_t index = *game.winner() == PlayerSide::Human ? 0U : 1U;
                    ++wins[player[index]];
                    winningShots[player[index]] += sideShots[index];
                    CHECK(!game.currentTurn());
                }
            }
            CHECK(wins[a] + wins[b] == 2U * pairs);
            std::cout << "[AI paired] " << names[a] << " vs " << names[b]
                      << ", " << 2U * pairs << " battles";
            for (const auto i : {a,b}) {
                std::cout << "; " << names[i] << " wins=" << wins[i]
                          << " (" << 100.0 * wins[i] / (2U * pairs) << "%)"
                          << ", mean winning shots=";
                if (wins[i]) {
                    std::cout << static_cast<double>(winningShots[i]) / wins[i];
                } else {
                    std::cout << "N/A"; // Mean undefined when the policy never won.
                }
                std::cout << ", mean decision us=" << times[i].sumUs / times[i].decisions
                          << ", max decision us=" << times[i].maxUs;
            }
            std::cout << '\n';
        }
    }
}

} // namespace

void runStage09(Runner &runner)
{
    runner.runCase("stage09.legal_targets", testLegalTargets);
    runner.runCase("stage09.medium_hunt_target", testMedium);
    runner.runCase("stage09.hard_placement_scores", testHard);
    runner.runCase("stage09.identical_fleet_benchmark", testIdenticalFleets);
    runner.runCase("stage09.balanced_battles", testBalancedGames);
}

} // namespace battleships::tests
