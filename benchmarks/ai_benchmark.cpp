#include "difficulty.h"
#include "fleetdeployment.h"
#include "gameengine.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>

namespace {
using namespace battleships;
using Clock = std::chrono::steady_clock;
constexpr std::array<Difficulty, 3> levels{{Difficulty::Easy, Difficulty::Medium, Difficulty::Hard}};
constexpr std::array<const char *, 3> names{{"Easy", "Medium", "Hard"}};

/** @brief Online statistics avoid retaining millions of raw observations. */
struct Sample
{
    std::uint64_t n = 0;
    double mean = 0, m2 = 0, maximum = 0;

    /** @brief Accumulate a sample using Welford's stable variance algorithm. */
    void add(double x)
    {
        ++n;
        const auto delta = x - mean;
        mean += delta / static_cast<double>(n);
        m2 += delta * (x - mean);
        maximum = std::max(maximum, x);
    }

    /** @brief Sample standard deviation, zero when fewer than two samples. */
    double sd() const { return n > 1 ? std::sqrt(std::max(0.0, m2 / (n - 1))) : 0.0; }
};

struct Results
{
    Sample winningShots, decisionUs;
    unsigned wins = 0, firstWins = 0;
};

/**
 * @brief Time only the strategy call, checking that it selects an unknown square.
 * @param level Index of the production strategy.
 * @param view Detached public observations only.
 * @param rng Side-specific random stream.
 * @param timings Destination for elapsed microseconds.
 * @return Valid target; throws if the strategy violates an invariant.
 */
Coordinate decide(std::size_t level, const TargetingView &view,
                  std::mt19937 &rng, Sample &timings)
{
    const auto &strategy = strategyFor(levels.at(level));
    const auto start = Clock::now();
    const auto target = strategy.selectTarget(view, rng);
    timings.add(std::chrono::duration<double, std::micro>(Clock::now() - start).count());
    if (!target || !target->isValid()
        || view.cells[target->row][target->column] != TargetCellState::Unknown) {
        throw std::runtime_error("invalid or repeated target");
    }
    return *target;
}

/**
 * @brief Generate the two legal fleets once per paired trial, then replay
 *        them with the two strategies exchanged. Side RNGs are also preserved.
 * @return Winning strategy index, or throw on any incomplete game.
 */
std::size_t duel(const GameEngine &initial, std::array<std::size_t, 2> assignment,
    std::array<std::uint32_t, 2> seeds, std::array<Results, 3> &results)
{
    auto game = initial;
    std::array<std::mt19937, 2> rng{{std::mt19937(seeds[0]), std::mt19937(seeds[1])}};
    std::array<unsigned, 2> shots{};
    while (game.phase() == GamePhase::Battle && game.shotCount() < GameEngine::kHistoryCapacity) {
        const auto side = game.currentTurn();
        if (!side) throw std::runtime_error("missing turn");
        const std::size_t index = *side == PlayerSide::Human ? 0 : 1;
        const auto level = assignment[index];
        const auto view = game.targetingView(*side);
        if (!view || !game.fire(*side, decide(level, *view, rng[index], results[level].decisionUs)).accepted()) {
            throw std::runtime_error("shot rejected");
        }
        ++shots[index];
    }
    if (game.phase() != GamePhase::Finished || !game.winner()) {
        throw std::runtime_error("unfinished match");
    }
    const std::size_t winner = *game.winner() == PlayerSide::Human ? 0 : 1;
    auto &result = results[assignment[winner]];
    ++result.wins;
    if (winner == 0) ++result.firstWins;
    result.winningShots.add(shots[winner]);
    return assignment[winner];
}

/** @brief Print one stable, machine-readable row; undefined winning mean is empty. */
void row(const char *kind, const char *name, const char *opponent, unsigned games,
         const Results &r, double lower, double upper)
{
    std::cout << kind << ',' << name << ',' << opponent << ',' << games << ','
        << r.wins << ',' << 100.0 * r.wins / games << ',' << r.firstWins << ',';
    if (r.winningShots.n) std::cout << r.winningShots.mean << ',' << r.winningShots.sd();
    else std::cout << ',';
    std::cout << ',' << r.decisionUs.n << ',' << r.decisionUs.mean << ',' << r.decisionUs.maximum << ',';
    if (lower >= 0) std::cout << lower << ',' << upper;
    else std::cout << ',';
    std::cout << '\n';
}

/** @brief Parse a bounded unsigned CLI argument; reject partial/negative values. */
unsigned number(const std::string &value, unsigned minimum, unsigned maximum)
{
    if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos)
        throw std::runtime_error("invalid unsigned option");
    std::size_t used = 0;
    const auto parsed = std::stoull(value, &used);
    if (used != value.size() || parsed < minimum || parsed > maximum)
        throw std::runtime_error("option outside allowed range");
    return static_cast<unsigned>(parsed);
}

} // namespace

/**
 * @brief Compare all distinct strategy pairs and separate identical-fleet trials.
 *
 * Defaults: 1,000 paired seeds per matchup (6,000 full games), and 1,000
 * identical target fleets (3,000 independent sink-all-fleet trials).
 * Confidence intervals use independent paired blocks, not individual games
 * treated as independent. All strategies are the production implementations.
 */
int main(int argc, char **argv)
{
    try {
        unsigned pairs = 1000, solo = 1000, seed = 11000;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--help") {
                std::cout << "Usage: battleships_ai_benchmark [--pairs 2..100000] [--solo 2..100000] [--seed 0..4294967295]\n";
                return 0;
            }
            if (i + 1 == argc) throw std::runtime_error("missing option value");
            const std::string value = argv[++i];
            if (arg == "--pairs") pairs = number(value, 2, 100000);
            else if (arg == "--solo") solo = number(value, 2, 100000);
            else if (arg == "--seed") seed = number(value, 0, std::numeric_limits<unsigned>::max());
            else throw std::runtime_error("unknown option");
        }
        // Separate deterministic experiment streams; no wall-clock seeding.
        std::mt19937 soloSeeds(seed), matchSeeds(seed ^ 0x9e3779b9U);
        std::array<Results, 3> single{};
        std::cout << std::fixed << std::setprecision(6)
            << "experiment,strategy,opponent,games,wins,win_pct,first_side_wins,mean_winning_shots,sd_winning_shots,decisions,mean_decision_us,max_decision_us,paired_ci95_lower_pct,paired_ci95_upper_pct\n";
        for (unsigned trial = 0; trial < solo; ++trial) {
            std::mt19937 layout(soloSeeds());
            const auto fleet = generateRandomFleet(layout);
            if (!fleet) throw std::runtime_error("fleet generation failed");
            const auto targetSeed = soloSeeds();
            for (std::size_t level = 0; level < levels.size(); ++level) {
                auto board = *fleet;
                std::mt19937 rng(targetSeed);
                unsigned shots = 0;
                while (!board.allShipsSunk() && shots < 100) {
                    const auto view = board.targetingView();
                    if (!board.receiveShot(decide(level, view, rng, single[level].decisionUs)).accepted())
                        throw std::runtime_error("solo shot rejected");
                    ++shots;
                }
                if (!board.allShipsSunk() || shots < kFleetOccupiedSquares)
                    throw std::runtime_error("solo trial failed");
                ++single[level].wins;
                single[level].winningShots.add(shots);
            }
        }
        for (std::size_t i = 0; i < levels.size(); ++i)
            row("solo", names[i], "same_fleet", solo, single[i], -1, -1);

        for (std::size_t a = 0; a < levels.size(); ++a) {
            for (std::size_t b = a + 1; b < levels.size(); ++b) {
                std::array<Results, 3> results{};
                Sample blockShares;
                // Reuse the same fleet and RNG seed series across matchups.
                auto seeds = matchSeeds;
                for (unsigned i = 0; i < pairs; ++i) {
                    std::mt19937 layout(seeds());
                    GameEngine initial;
                    if (!initial.autoDeployFleet(PlayerSide::Human, layout)
                        || !initial.autoDeployFleet(PlayerSide::Computer, layout)
                        || initial.startBattle() != StartResult::Started)
                        throw std::runtime_error("duel deployment failed");
                    const std::array<std::uint32_t, 2> rngSeeds{{
                        static_cast<std::uint32_t>(seeds()), static_cast<std::uint32_t>(seeds())}};
                    const auto winner1 = duel(initial, {{a,b}}, rngSeeds, results);
                    const auto winner2 = duel(initial, {{b,a}}, rngSeeds, results);
                    blockShares.add((static_cast<int>(winner1 == a)
                        + static_cast<int>(winner2 == a)) / 2.0);
                }
                if (results[a].wins + results[b].wins != 2U * pairs)
                    throw std::runtime_error("incorrect match totals");
                const double margin = 1.96 * blockShares.sd() / std::sqrt(static_cast<double>(pairs));
                const double low = std::max(0.0, blockShares.mean - margin);
                const double high = std::min(1.0, blockShares.mean + margin);
                // A zero-variance normal interval would misleadingly assert certainty.
                const bool estimable = blockShares.sd() > 0;
                row("duel", names[a], names[b], 2U * pairs, results[a],
                    estimable ? low*100 : -1, high*100);
                row("duel", names[b], names[a], 2U * pairs, results[b],
                    estimable ? (1-high)*100 : -1, (1-low)*100);
            }
        }
        if (!std::cout) throw std::runtime_error("output failed");
        std::cerr << "Benchmark completed: " << 6ULL*pairs << " paired games, "
                  << 3ULL*solo << " solo trials; seed=" << seed << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Benchmark failed: " << error.what() << '\n';
        return 1;
    }
}
