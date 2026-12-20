# Stage 9 verification — v0.9.0 (20 December 2026)

## Baseline and implementation

- Input archive: Battleships_Stage08_v0.8.0_Source(2).zip.
- SHA-256: ac64478982af13615c171404161ec54bb042ebddf66633a772f8080c86eff2a1
- All ten files under src/core and both BoardWidget production files are
  unchanged byte for byte. The ComputerStrategy interface is also unchanged.
- Added independent Qt-free Medium and Hard strategy classes, shared legal
  target selection and difficulty factory. Easy now delegates to the shared
  all-zero-score selector with identical row-major ordering and uniform
  tie distribution.
- MainWindow adds exclusive Settings > Difficulty actions, initial Medium
  selection, phase label, deployment-only selection and battle/finished lock.
  New Game retains the last choice. Existing engine, board presentation,
  history, timer, reset confirmation and winner handling are preserved.
- No tracked source files removed. No new executable or platform-specific
  source needs to be copied into the repository.

## Build and source-graph verification

Native Debian GNU/Linux 13 x86-64, GCC 14.2.0, CMake 3.31.6 and Qt 6.8.2.
Separate native Debug and Release builds configured and compiled with
-Wall -Wextra -Wpedantic -Werror. Qt/CMake use the verification sysroot.
Qt discovery reported optional XKB development metadata absent; the builds
and Qt offscreen tests succeeded.

| CTest suite | Debug | Release |
|---|---|---|
| stage03_core | PASS | PASS |
| stage04_rules | PASS | PASS |
| stage05_exhaustive | PASS | PASS |
| stage07_deployment_core | PASS | PASS |
| stage08_combat_core | PASS | PASS |
| stage09_ai | PASS | PASS |
| stage06_boards | PASS | PASS |
| stage07_deployment_gui | PASS | PASS |
| stage08_combat_gui | PASS | PASS |
| stage09_difficulty_gui | PASS | PASS |
| stage02_smoke | PASS | PASS |
| Total | 11/11 | 11/11 |

A distinct isolated tree contained CMakeLists.txt, src/core, src/ai and only
the six headless test suites with common fixtures/harness. No src/gui,
src/main.cpp, GUI tests or GUI resources were copied. With
BATTLESHIPS_BUILD_GUI=OFF, both independent Debug and Release builds passed
all six CTest entries. ldd shows the isolated Release executable has only
standard C++/system dynamic libraries, not Qt. Native application and test
executables have executable permissions. No binaries or build directories
are included in the source delivery.

After refining the optional screenshot location and displaying N/A rather
than zero for the undefined mean winning shots when a policy wins no games,
the affected Stage 8/9 GUI and Stage 9 core cases were rebuilt and rerun
successfully in both configurations, including the isolated Stage 9 suite.

## Regression counts

| Component | Cases | Checks |
|---|---:|---:|
| Retained headless Stage 3–8 | 23 | 16,155,817 |
| New headless Stage 9 | 5 | 225,892 |
| Stage 6 board GUI | 4 | 2,959 |
| Stage 7 deployment GUI | 3 | 1,501 |
| Stage 8 combat GUI (adapted for selected Easy) | 3 | 49,681 |
| Stage 9 difficulty/full-game GUI | 3 | 43,760 |
| Total, excluding separate application smoke | 41 | 16,479,610 |

Zero failures on the documented host. The Stage 8 GUI path now explicitly
selects Easy and checks level lock/retention through the common test path;
the check count increased by 33. Optional screenshot adds one check.

## AI comparison: identical target fleets

Observed final native Release run. Layout seeds 9200 through 9327; each
strategy received a fresh copy of each of the same 128 complete target fleets.
Targeting seeds 9300 through 9427 used independent generators. All ships
were sunk in each trial.

| Level | Fleets | Mean shots to sink all five | Mean selection (µs) | Maximum selection (µs) |
|---|---:|---:|---:|---:|
| Easy | 128 | 95.61 | 0.25 | 126.14 |
| Medium | 128 | 51.30 | 0.59 | 40.55 |
| Hard | 128 | 45.80 | 3.88 | 212.95 |

The same shot means occurred in Debug. Debug means for Easy/Medium/Hard
were 1.36/6.51/24.84 µs; Hard's observed maximum was 4006.77 µs
(about 4.01 ms), well within the provisional 250 ms development threshold
on this host. Wall-clock maxima are sensitive to scheduling and load; this
is not a real-time guarantee.

## AI comparison: balanced head-to-head games

32 paired layout seeds per strategy pairing, replayed with strategy sides
exchanged (64 games per pairing, 192 games total). Each player has equal
opportunity to act first. Native Release observations from the final run:

| Pairing | Wins (first listed) | Wins (second listed) | Mean winning shots (first / second) | Mean selection µs (first / second) | Max selection µs (first / second) |
|---|---:|---:|---|---|---|
| Easy vs Medium | 0 (0%) | 64 (100%) | N/A / 51.08 | 0.32 / 0.67 | 113.60 / 128.56 |
| Easy vs Hard | 0 (0%) | 64 (100%) | N/A / 45.92 | 0.24 / 2.68 | 21.63 / 38.37 |
| Medium vs Hard | 22 (34.38%) | 42 (65.62%) | 45.23 / 42.71 | 0.50 / 2.84 | 20.38 / 180.70 |

The same win counts occurred in Debug. Timings are measured around the
strategy call (not the engine shot, fleet deployment, view creation or
presentation delay). Neither relative strength nor latency is guaranteed
for all fleet layouts, random streams, platforms, or CPU loads. Count
heuristics treat hypothetical vessels independently and do not represent
exact joint fleet probabilities. No assertion requires one strategy to
win a particular proportion of games.

To repeat:

```sh
./build-core-release/battleships_regression_tests --suite stage09
```

## Functional checks and limitations

- All 100 sole-available targets and exhausted views checked for every policy.
- Reproducible complete target sequences with no repeats, and hidden-layout
  equivalence for equal public views. No policy receives an owner board.
- Medium checks cover parity, corner hit, inferred orientation, blocked-axis
  fallback, gap bridging, and the fact that adjacent sunk cells aren't
  automatically excluded.
- Hard score maps checked cell-by-cell using an independent candidate-centered
  oracle, fixed analytic counts, sunk-identity handling, equal-length
  identities, and real game snapshots. Compatible placements overlapping
  Miss/Sunk cells are excluded, while adjacent placements remain possible.
- Actual Qt complete games verify Easy, Medium and Hard, including both
  winners, board states, counts, chronological log, selection lock and reset.
- The optional GUI screenshot captures the actual Hard game after 60 accepted
  moves with a deliberately water-first human test trajectory; it is not a
  mock-up or an expected normal human play pattern.
- Native Windows MinGW/MSVC and Ubuntu 24.04 desktop builds were not run.
  Qt 6.2+ / C++17 are retained as minimum targets; physical input, display
  scaling and native themes require target-desktop checks. No new sanitizer
  campaign was performed. Random decisions and check counts may differ across
  standard-library implementations.

## Updating existing working tree

Extract the cumulative Stage 9 archive over your existing Stage 8 tree,
preserve the existing Git repository and original SRS, then configure and
build Debug and Release independently. No obsolete new files need deletion;
the old ai/.gitkeep and core/.gitkeep should already be absent. No Git remote
operations were made.
