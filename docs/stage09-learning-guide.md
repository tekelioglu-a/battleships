# Stage 9 — Computer opponent AI (v0.9.0)

## Purpose

The same GameEngine, Qt BoardWidget classes and combat controller are retained.
Stage 9 replaces one fixed computer policy with a choice of three independent
strategies. The game is still turn-based; a hit does not award another turn.

## 1. The strategy pattern

The ComputerStrategy interface is unchanged from Stage 8. Each implementation
receives only a public TargetingView and the caller's independent mt19937 random
engine. It returns an optional coordinate. The factory strategyFor(Difficulty)
provides an immutable strategy reference; MainWindow invokes the common
interface without knowing the policy's algorithm.

| Source file | Responsibility |
|---|---|
| computerstrategy.h | Abstract targeting operation. |
| randomstrategy.* | Easy, all eligible squares receive equal priority. |
| hunttargetstrategy.* | Medium, checkerboard hunt and unresolved-hit follow-up. |
| placementstrategy.* | Hard, enumerate possible surviving vessel placements. |
| targetselection.* | Shared highest-score candidate selection and random tie break. |
| difficulty.* | Domain-level difficulty enum and strategy factory. |

There are no mutable target queues to clear when a new game starts. Each turn
reads the current detached observations. All three policies are independent of
Qt and have no access to the game's opponent owner board.

## 2. Easy — uniform random

The original Easy algorithm remains equivalent. It assigns every square zero
priority. The common selector enumerates only Unknown squares in row-major
order, samples uniformly among tied highest scores, and returns nullopt when
none remain. A prior shot cannot be chosen again.

## 3. Medium — hunt and target

With no unresolved hits, Medium hunts even checkerboard squares first: every
horizontal or vertical ship of length two or more covers both parities. If no
preferred square remains, other unshot squares are still candidates.

Following a hit, adjacent north/south/east/west unshot squares have higher
priority. An extension of two contiguous aligned hits or the gap between two
aligned hits has the highest priority. For example, after hits at D4 and D5,
D3 or D6 is preferred when available. If these cells are blocked, perpendicular
neighbours and other unresolved hits remain eligible.

The interpretation is tentative: ships may touch, so adjacent hits need not
be part of one vessel. A confirmed sunk square no longer acts as a hit anchor.
The algorithm never excludes a square simply because it neighbours a sunk ship.

## 4. Hard — placement-count scoring

For each surviving fleet identity, enumerate each horizontal and vertical
origin that fits within the 10 x 10 board. A hypothetical placement is
compatible if:

- It does not occupy a confirmed Miss or Sunk cell.
- It contains at least one Unknown cell. A completely hit vessel would have
  been announced as sunk, so it cannot be an unsunk hypothesis.
- It is for an identity not listed among the announced sunk ships.

A compatible placement adds one count to each Unknown square it covers.
A second score grid counts only placements that also contain a confirmed
unresolved Hit. When this second grid has a positive count, the strategy
chooses a maximum from it. Otherwise it hunts using the total count grid.
Ties are selected uniformly. Even if all heuristic scores are zero, Unknown
squares remain legal; no invented information or infinite retry is needed.

On a completely unshot grid, the corner has 10 hypothetical placements
(two orientations for each of five ships). An appropriately central cell
has 34 (two orientations times the sum of lengths, 17). Confirmed misses
and sunk squares reduce counts; each remaining identity contributes separately,
including the two different three-square vessels.

This is **not** a mathematically exact probability of occupation: surviving
vessels are scored independently, rather than jointly enforcing non-overlap
between all hypothetical vessels or modeling the deployment distribution.
It is a bounded, explainable heuristic.

## 5. Shared selector and difficulty controls

selectBestTarget is the one implementation of legal selection and tie-breaking.
All strategies provide a 10 x 10 score array. The selector ignores every
non-Unknown square, collects the maximum-scoring candidates, and makes a
single bounded random selection. Easy uses zeros, Medium uses four priority
ranks, Hard uses counted placements.

Settings > Difficulty uses a Qt exclusive QActionGroup. Medium is the initial
default (from the Stage 1 SRS); users may change selection during deployment.
Once Start Battle succeeds, all difficulty options are disabled. The selected
level is displayed throughout the battle and retained on New Game. The
existing timer uses the selected stateless policy and the existing rules
submission path; changes in difficulty cannot affect placement randomness.

## 6. Comparative experiments

Run the headless Stage 9 suite to repeat both comparisons:

```sh
./build-core-release/battleships_regression_tests --suite stage09
```

First, generate 128 seeded fleet layouts and let each of the three policies
sink a fresh copy of each fleet. Compare average shots, holding target layouts
constant. Second, play 32 pairs for each of the three strategy pairings,
swapping strategy sides for the second game in every pair. Use the same two
fleet layouts in the pair, giving each policy equal first-player opportunity.
Report observed win counts, shots among winning games and decision timing.

These are finite sample experiments: Hard is not guaranteed to beat Medium
in every game. Timing measurements exclude the board construction, cosmetic
350 ms delay and input handling, and may depend on hardware and load.

## 7. Learning exercises

- Trace how each strategy handles a corner hit and a line of two hits.
- Explain why a confirmed sunk ship cannot forbid all adjacent cells.
- Calculate the Hard score of a corner on a blank board (10).
- Inspect which files can compile when Qt and src/gui are completely absent.
- Repeat the benchmark in Release and investigate how the result differs
  across seed sets and compilers.

The accompanying verification report documents the measured results and
platform limitations.
