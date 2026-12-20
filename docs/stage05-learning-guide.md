# Stage 5 — Automated testing

Version 0.5.0 | Learning guide

## 1. Why do we test now?

We have already separated the rules from the user interface. We can therefore
test the engine without launching a window or waiting for human input. If a
later stage changes a rule accidentally, the same tests should detect the
regression before we release that stage.

A **test case** is a named group of related checks. A **check** compares an
actual result against an expected result. This version executes 18 named
engine test cases containing millions of individual checks, not millions of
independent test functions.

## 2. Project structure

The CMake target `battleships_core` is the unchanged production library.
The executable `battleships_regression_tests` links that library. The Qt
application also links the library, but does not link the test sources.

| File | Responsibility |
|---|---|
| tests/regression_main.cpp | Command-line parsing, suite selection and final exit status. |
| tests/test_support.h/.cpp | Named cases, assertions, counters and failure reporting. |
| tests/test_fixtures.h/.cpp | Shared, independently specified ship geometry and test utilities. |
| tests/stage03_core_tests.cpp | Earlier coordinate, geometry and placement regression. |
| tests/stage04_rules_tests.cpp | Earlier board combat, lifecycle, history and victory tests. |
| tests/stage05_exhaustive_tests.cpp | Systematic enumeration and independent reference-model checks. |

The previous separate test main functions and duplicated expectation/fixture
helpers are no longer necessary. This follows single-point maintenance:
changing the shared reporting logic now affects every suite.

## 3. Assertions and failure reports

Consider a repeated shot against a board after the first shot:

```cpp
CHECK(board.receiveShot({0, 0}).outcome == ShotOutcome::AlreadyTargeted);
```

The expression is evaluated, its result recorded, and file and line information
reported if it fails. Unlike the standard C assert macro, our CHECK remains
active after defining NDEBUG for Release builds. REQUIRE is for prerequisites:
a failed REQUIRE stops its containing void function so that the code does not
continue assuming a required object or condition exists. Both count failures.
The runner reports totals and returns a nonzero process exit status if any
case fails. This lets CTest and automated pipelines recognize a failure.

## 4. Exhaustive placement coverage

A ship of length L has 10 × (11 − L) horizontal placements on a 10 × 10 board
and the same number of vertical placements. The five fleet identities are
distinct, even when their lengths are equal.

| Ship length | Horizontal | Vertical | Total for one identity |
|---:|---:|---:|---:|
| 5 | 60 | 60 | 120 |
| 4 | 70 | 70 | 140 |
| 3 (cruiser) | 80 | 80 | 160 |
| 3 (submarine) | 80 | 80 | 160 |
| 2 | 90 | 90 | 180 |
| Total | 380 | 380 | 760 |

The test enumerates each identity, both orientations, and coordinates from
−1 through 10 for both axes. This includes the board and a one-cell halo:
5 × 2 × 12 × 12 = 1,440 candidates, of which 760 are valid and 680 invalid.
It checks both the preview and actual placement functions, empty-state
preservation on rejection, exact valid geometry and both engine owners.

A coordinate represents an integer pair; testing every possible pair of
machine integer values is not practical. A representative partition also
tests INT_MIN, INT_MAX, edge neighbors and invalid enum values. This complements
the exhaustive finite placement enumeration.

## 5. Two-ship combinations

There are 760 × 760 = 577,600 ordered pairs of valid individual deployments.
A pair can be invalid together even when each member fits an empty board.
An independent 100-bit occupancy mask represents each ship's occupied cells.
Intersecting masks determine overlap without calling the production
placement validator.

The result categories are 421,928 legal pairs, 38,072 overlaps between
different identities, and 117,600 duplicate identities. Same-identity
rejection takes precedence over overlap. The test verifies stored geometry
and counts remain unchanged after rejected insertions.

Touching ships are allowed by our specification; sharing a cell is not.

## 6. Sinking and winning

A ship of length L has L! possible orders in which its segments can be hit.
The tests extend each legal individual placement to a complete fixture and
try every segment permutation at each position. A final segment must
produce Sunk, all previous segments Hit, and repeated shots must be rejected
without new damage. Expected sunk geometry and neighboring cells are checked.

| Fleet identity | Placement count | Segment orders | Combined sequences |
|---|---:|---:|---:|
| Aircraft carrier | 120 | 120 | 14,400 |
| Battleship | 140 | 24 | 3,360 |
| Cruiser | 160 | 6 | 960 |
| Submarine | 160 | 6 | 960 |
| Destroyer | 180 | 2 | 360 |
| Total | 760 | | 20,040 |

There are also 5! = 120 possible orders in which the five ships can sink.
The test plays all of these orders for each winner, using legal misses by
the other side so that turns alternate. There must be no winner before
the final sinking and no accepted shot after victory.

## 7. Independent reference model and reproducibility

A test should not calculate an expected result using the same function that
it is testing. The reference model specifies dimensions and fleet lengths
independently, creates ship geometry from coordinates, and tracks damage and
incoming shots in its own masks and counters.

Thirty-two seeded games independently generate two complete valid layouts and
distinct shot permutations. At accepted moves and after batches of deliberately
invalid attempts, the model compares owner and targeting views on both boards,
ship damage, fleet counts, history, turn progression and victory.

A fixed mt19937 seed and explicitly specified Fisher-Yates shuffle with unbiased
index selection make runs reproducible. We also use that shuffle in the retained
64 Stage 4 fixture games. These are tests, not the runtime computer opponent.

## 8. Run tests before continuing

From Qt Creator choose the regression executable as the run target. The
default runs all suites. The argument --suite stage05 selects only the newest
testing suite. Alternatively from the project directory, after configuration
and build:

```sh
ctest --test-dir build-debug --output-on-failure
ctest --test-dir build-debug -R '^stage05_exhaustive$' --output-on-failure
```

The --list argument to the regression executable prints the suite names.
Check that the summary contains zero failures. Correct any failures and rerun
the complete suite before the next stage. Never delete a failing test merely
to make the suite pass.

## 9. What remains untested?

The placement enumeration and ordered pair coverage are exhaustive only
within their explicitly defined domains. We do not enumerate every five-ship
layout or every possible game history. Selected full-fleet layouts, varied
games and the retained maximal-length game supplement the exhaustive cases.
GUI interaction, computer strategy and deployment UI belong to later stages.
See stage05-verification.md for the builds actually run.
