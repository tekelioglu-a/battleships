# Engine regression tests

All tests reside in one standard C++17 executable, `battleships_regression_tests`,
with no Qt or display dependency. All checks remain enabled in Release even
when NDEBUG is defined. Failure diagnostics identify the case, source file,
line and expression; a failing run returns exit code 1.

## Named CTest suites

| CTest name | Runner selector | Cases | Executed checks |
|---|---|---:|---:|
| stage03_core | --suite stage03 | 5 | 94,867 |
| stage04_rules | --suite stage04 | 6 | 113,607 |
| stage05_exhaustive | --suite stage05 | 7 | 15,227,849 |
| All engine suites | no arguments | 18 | 15,436,323 |

The two earlier CTest names are retained. Only the executable targets have
changed. Running the executable once with no arguments is equivalent to
executing the three headless CTest suites.

### Stage 3

- Coordinate and fleet type validity.
- Exhaustive ship geometry and boundary checks.
- Empty board, rejected placements, overlaps and atomic failures.
- Full fleet, touching ships, occupancy snapshots, copies and reset.

### Stage 4

- Board shots, repeated/outside shots, sinking, targeting view and reset.
- Deployment/start gates, human-first turns and chronological history.
- Rejected turns, reset during play and post-sinking repeats.
- Hidden-information equivalence across layouts; no ordinary hit identity.
- Both winners, maximum-length legal game, game-over lockout and final reveal.
- 64 seeded shuffled fixture games with independent geometry/damage oracle.

The prior test bodies are retained with the shared harness and fixtures. The
shuffle now uses a specified deterministic algorithm rather than std::shuffle,
so the totals and win distribution are not identical to earlier Stage 4 runs.

### Stage 5

| Test group | Scope |
|---|---|
| all_individual_placements | Every ship and orientation at every origin on the board and one-cell halo. |
| invalid_input_partitions | Representative extreme integers, invalid enum values and rejection precedence. |
| all_ordered_placement_pairs | 760 × 760 pairs, including overlaps, touching and duplicate ship types. |
| complete_fleet_placement_orders | Two fixture layouts, all 5! deployment permutations. |
| all_segment_hit_orders | Every legal placement and every permutation of its segments. |
| every_victory_order | All 5! ship-sinking sequences for each winner. |
| varied_layout_model_games | 32 seeded full games with different valid fleet geometries and independent state checks. |

The tests are exhaustive within these finite domains, not over every possible
five-ship fleet arrangement, integer argument, or complete sequence of shots.

### Stage 6 graphical board regression

The separate `battleships_board_tests` executable links the actual
`battleships_widgets` library and uses the common always-on test harness.
It requires Qt 6 Widgets, but no QtTest dependency. CTest runs it on the
offscreen platform under the name `stage06_boards`.

| Case | Checks | What is verified |
|---|---:|---|
| stage06.geometry | 2,581 | All cells across five sizes, labels, half-open bounds, non-finite coordinates, tiny geometry. |
| stage06.mouse_signals | 206 | Qt mouse delivery, all 100 clicks and hovers, invalid/other buttons, hover exit, no state mutation. |
| stage06.snapshots_rendering | 144 | Snapshot isolation, own/sunk geometry, actual image changes after shots, identical hidden-layout renders. |
| stage06.application_window | 28 | Both widget instances, sample states, resize, status signal/slot integration. |
| Total | 2,959 | Zero failures in Debug and Release. |

Optional `--snapshot PATH` runs one additional check to save the window image.
These checks are separate from the headless engine count.

### GUI smoke

The retained `stage02_smoke` CTest case is registered when BATTLESHIPS_BUILD_GUI
is ON. It starts the GUI on the offscreen platform, checks the window and menus
and triggers Exit. It is separate from the engine regression count.

## Running the tests

Run the regression executable with no arguments for all cases, or use
`--suite stage03`, `--suite stage04`, `--suite stage05`, `--list` or `--help`.

```sh
ctest --test-dir build-debug --output-on-failure
ctest --test-dir build-release --output-on-failure
ctest --test-dir build-debug -R '^stage06_boards$' --output-on-failure
```

For multi-config generators, add `-C Debug` or `-C Release`.
See the root README for full/independent build instructions and
`docs/stage06-verification.md` for recorded outcomes.
