# Stage 11 — AI experimental evaluation

## Environment and sample design

Native Debian GNU/Linux 13 x86-64, GCC 14.2.0, CMake 3.31.6,
Release build of the Qt-independent benchmark. The host reported an
AMD EPYC 9V74 processor. This was a shared virtual environment, so
wall-clock timings include scheduling noise and are not latency guarantees.

Command: battleships_ai_benchmark --pairs 1000 --solo 1000 --seed 11000

For each of 1,000 solo seeds, all three existing AI strategies attack a copy
of the same generated fleet, using an identical initial target RNG seed.
Every trial ends only after sinking the entire fleet. This compares shot
efficiency without opponent censoring.

For each of Easy/Medium, Easy/Hard and Medium/Hard, 1,000 independent seeded
fleet pairs are generated. Each pair is played twice, swapping the strategy
assignments while preserving both ship layouts and each side's RNG seed.
The same seeded pairs are used across matchups. Human/Computer engine slots
are merely simulations of player one/player two. This balances first-move
advantage while allowing both players to use the exact existing production AI.

A full duel ends at the first sinking of all five opponent ships.
Mean winning shots are the number of shots fired by the *winning strategy*,
not the combined number of turns. Means for a strategy with no wins are
undefined. All 6,000 full games and 3,000 solo trials completed legally.
The CSV contains 751,030 measured strategy decisions across both experiments.

## Shot efficiency: 1,000 identical target fleets per strategy

| Strategy | Mean shots to sink all ships | Sample standard deviation |
|---|---:|---:|
| Easy | 95.302 | 5.005 |
| Medium | 51.742 | 8.396 |
| Hard | 46.483 | 8.956 |

Medium requires about 45.7% fewer shots than Easy; Hard requires about 51.2%
fewer than Easy and 10.2% fewer than Medium. This is a comparison on the
project's random fleet generator, not a guarantee against every layout.

## Complete head-to-head battles

| Matchup | Wins first listed | Wins second listed | First listed win rate |
|---|---:|---:|---:|
| Easy vs Medium | 0 | 2,000 | 0.00% |
| Easy vs Hard | 0 | 2,000 | 0.00% |
| Medium vs Hard | 641 | 1,359 | 32.05% |

Hard won 67.95% against Medium. The paired-block approximate 95% interval
for Hard's win share is 65.90%–70.00%; it uses the sample standard deviation
of each two-game block's win fraction, rather than falsely treating both
games as statistically independent. The interval is a normal approximation,
not an exact guarantee or correction for multiple comparisons.
Zero-variance samples (the observed Easy matchups) omit the interval.
Observed 0/2,000 and 2,000/2,000 are not proof of impossibility/certainty.

| Winning strategy | Opponent | Mean winning shots |
|---|---|---:|
| Medium | Easy | 51.192 |
| Hard | Easy | 45.873 |
| Medium | Hard | 43.761 |
| Hard | Medium | 42.745 |

Winning-shot averages in head-to-head games are conditional on winning;
the solo experiment is the less biased way to compare full-fleet completion
efficiency. Medium/Hard matches produced 1,037 first-slot wins in 2,000
games (51.85%). First player advantage was balanced by swapping assignments.

## Execution timing

Only the production strategy's selectTarget invocation is timed
using std::chrono::steady_clock, excluding GUI, deliberate computer delays,
fleet setup and application of shots. The CSV records decision count,
arithmetic mean and maximum observed latency for each experiment and
strategy. Clock and scheduling overhead are included.

Weighted mean over all duels, by decision count:

| Strategy | Decisions timed in duels | Mean decision time (microseconds) |
|---|---:|---:|
| Easy | 192,129 | 0.233 |
| Medium | 187,827 | 0.481 |
| Hard | 177,547 | 3.104 |

Hard trades additional computation for improved target quality. It requires
roughly 6.5 times Medium's mean decision time in this run, but that is
approximately three microseconds per decision on this host, excluding
GUI delay. Raw solo and maximum latencies exhibit preemption/outliers
(e.g. a Medium solo call above 100 ms); do not interpret maxima as
algorithmic worst-case bounds or assume Windows/other CPU timings match.
Repeat on an idle target machine and compare repeated runs for reliable
performance optimisation. No algorithm changes or claims of optimisation
are made in Stage 11; this is the baseline against which to measure them.

## Future optional machine-learning stage

Consider a policy that uses only public shot observations and remaining
ship identities to predict promising squares. Train on separate fixed
seed ranges, reserve disjoint validation/test seed ranges, then evaluate
the learned policy with the same identical-fleet and side-swapped harness.
Compare mean shots, wins, latency, inference resource requirements and
legal-move invariants. A trained policy may not outperform the conventional
Hard model; retain the existing algorithms as baselines. Do not use the
hidden target fleet as a policy input.

Raw results: benchmarks/stage11_results.csv. The executable's CLI exposes
the number of paired trials, solo trials and starting seed.
