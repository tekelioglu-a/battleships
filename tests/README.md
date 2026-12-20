# Engine regression tests

All engine tests reside in one standard C++17 executable, `battleships_regression_tests`,
with no Qt or display dependency. All checks remain enabled in Release even
when NDEBUG is defined. Failure diagnostics identify the case, source file,
line and expression; a failing run returns exit code 1.

## Named CTest suites

| CTest name | Runner selector | Cases | Executed checks |
|---|---|---:|---:|
| stage03_core | --suite stage03 | 5 | 94,867 |
| stage04_rules | --suite stage04 | 6 | 113,607 |
| stage05_exhaustive | --suite stage05 | 7 | 15,227,849 |
| stage07_deployment_core | --suite stage07 | 3 | 464,779 |
| All engine suites | no arguments | 21 | 15,901,102 |

All earlier CTest names are retained. Running the engine executable once
with no arguments is equivalent to running the four headless CTest suites.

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

### Stage 7 core deployment regression

| Case | Checks | Scope |
|---|---:|---|
| stage07.reposition_candidates | 374,413 | 2,880 placement edits on both fixtures: all identities, orientations and origins in board and one-cell halo. |
| stage07.editing_lifecycle | 161 | Empty/complete fleet, self-overlap, removal, strict duplicate semantics, invalid enum/coordinate values, phase gates, confirmation, secrecy and reset. |
| stage07.generated_fleets | 90,205 | 512 generated fleets over 256 seeds and both owners, independent geometry checks, same-seed repeatability in this implementation. |
| Total | 464,779 | Zero failures in Debug and Release. |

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
| stage06.application_window | 28 | Both widget instances, live initial state, resize, status signal/slot integration. |
| Total | 2,959 | Zero failures in Debug and Release. |

Optional `--snapshot PATH` runs one additional check to save the window image.
These checks are separate from the headless engine count.

### Stage 7 deployment GUI regression

`battleships_deployment_tests` uses the actual MainWindow and widgets and the
common GUI event/painting helpers. CTest name: `stage07_deployment_gui`.

| Case | Checks | Scope |
|---|---:|---|
| stage07.preview_reposition | 242 | Valid/invalid pixels, rotation without mutation, overlap/bounds rejection, next selection, reposition/removal, enemy click safety and clear. |
| stage07.manual_confirmation | 637 | Place all identities via actual Qt events; incomplete/full confirmation gate; remove/re-place; locked post-confirmation controls. |
| stage07.automatic_reset | 622 | Auto replace partial fleet, verify complete geometry count and hidden opponent, cancel/accept New Game, inspect after confirmation. |
| Total | 1,501 | Zero failures; optional image snapshot adds one check. |

The same test passed at QT_SCALE_FACTOR=1.5. These cases do not require QtTest.

### GUI smoke

The retained `stage02_smoke` CTest case is registered when BATTLESHIPS_BUILD_GUI
is ON. It starts the GUI on the offscreen platform, checks the window and menus (including the now enabled New Game action)
and triggers Exit. It is separate from the engine regression count.

## Running the tests

Run the regression executable with no arguments for all cases, or use
`--suite stage03`, `--suite stage04`, `--suite stage05`, `--suite stage07`, `--list` or `--help`.

```sh
ctest --test-dir build-debug --output-on-failure
ctest --test-dir build-release --output-on-failure
ctest --test-dir build-debug -R '^stage07_deployment_' --output-on-failure
```

For multi-config generators, add `-C Debug` or `-C Release`.
See the root README for full/independent build instructions and
`docs/stage07-verification.md` for recorded outcomes.
