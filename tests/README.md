# Engine regression tests

All engine and AI tests reside in one standard C++17 executable, `battleships_regression_tests`,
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
| stage08_combat_core | --suite stage08 | 2 | 254,715 |
| stage09_ai | --suite stage09 | 5 | 225,892 |
| stage10_probability | --suite stage10 | 3 | 535,021 |
| All engine/AI suites | no arguments | 31 | 16,916,730 |

All earlier CTest names are retained. Running the engine executable once
with no arguments is equivalent to running the seven headless CTest suites.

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

### Stage 8 core combat regression

| Case | Checks | Scope |
|---|---:|---|
| stage08.legal_random_candidates | 38,857 | Every possible sole unknown square, exhaustion, 128 complete 100-square permutations, independence from prior hit/miss outcomes. |
| stage08.complete_random_games | 215,858 | 64 seeded complete randomized games; legal deployment, alternative turns, accepted history, no repeated targets, secrecy, win and reset. |
| Total | 254,715 | Zero failures on the verification host. |

Counts for randomized complete games may differ across standard-library
implementations because their distribution mapping may differ.

### Stage 9 computer strategy regression

| Case | Checks | Scope |
|---|---:|---|
| stage09.legal_targets | 14,764 | All last candidates and exhausted masks for all levels, deterministic public-information selection and complete no-repeat sequences. |
| stage09.medium_hunt_target | 640 | Checkerboard hunt, corner hits, alignment, blocked-axis fallback, sunk cells and gap bridging. |
| stage09.hard_placement_scores | 27,267 | Analytic counts, independently enumerated candidate score oracle, actual public board snapshots, touching/sunk and equal length identities. |
| stage09.identical_fleet_benchmark | 74,894 | 128 identical randomized fleets per level independently attacked until sunk; report shots and latency. |
| stage09.balanced_battles | 108,327 | 32 pairs per strategy pairing, swapped sides (192 games), verify legal moves and report wins, shots and elapsed selection time. |
| Total | 225,892 | Zero failures on verification host. |

Timing is measured only around selection, not fleet generation, engine
actions or the UI delay; wall-clock results vary with machine load. Results
are empirical, not guaranteed skill rankings. See the verification report.

### Stage 10 placement-count regression

| Case | Checks | Scope |
|---|---:|---|
| stage10.exact_counts | 791 | Initial 760 placements, exact corner and central coverage, sum, corner miss/hit, exhausted/zero-score legal fallback. |
| stage10.exhaustive_runs | 311,756 | Every ternary pattern on a six-square horizontal and vertical run (1,458 scenarios); independent run-window count oracle. |
| stage10.live_analysis | 222,474 | 32 seeded complete real Board games; verify counts per surviving identity, active mode, exact maximum selection and tested-cell exclusion. |
| Total | 535,021 | Zero failures on the verification host. |

The oracle counts windows in maximal runs rather than traversing individual
origins. Stage 9's independent candidate-centered cell score oracle is also
retained, so aggregate and per-cell results are independently tested.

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

### Stage 8 combat GUI regression

The `battleships_combat_tests` executable tests the real MainWindow and
BoardWidget using Qt mouse events, an independent test-owned reference
engine, seeded random streams and public visible controls. CTest:
`stage08_combat_gui`.

| Case | Checks | Scope |
|---|---:|---|
| stage08.human_victory | 7,460 | Full game, both boards compared for every accepted shot, log, counts, out-of-turn/repeated clicks, final reveal and game-over reset. |
| stage08.computer_victory | 42,206 | Full game with computer win and surviving enemy ships revealed; same board and log comparisons. |
| stage08.timer_lifecycle | 15 | Cancel/accept restart while awaiting computer; close while pending. |
| Total | 49,681 | Zero failures on the verification host. |

Optional `--snapshot PATH` adds one check. The winning scenario and exact
check counts depend on the library's random mapping. No private MainWindow
engine is retrieved by tests.

### Stage 9 difficulty GUI regression

The shared `battleships_combat_tests` executable accepts
`--suite stage08` or `--suite stage09` (no selector runs both). Stage 8
explicitly selects Easy, preserving the earlier random-opponent regression
under the now-Medium default. It now executes 49,681 checks on the verification
host, including the shared level-selection/lock checks.

| Case | Checks | Scope |
|---|---:|---|
| stage09.difficulty_selection | 11 | Default Medium, exclusive selection, visible label, preserve fleet. |
| stage09.medium_game | 18,597 | Complete actual GUI game and reference trajectory for Medium, locked selection and restart. |
| stage09.hard_game | 25,152 | Complete actual GUI game and reference trajectory for Hard, locked selection and restart. |
| Total | 43,760 | Zero failures on verification host. |

Snapshot capture optionally adds one check. Counts may vary with the runtime
standard-library random distribution and resulting game length.

### Stage 10 heatmap GUI regression

The `battleships_heatmap_tests` executable drives the real MainWindow and
modeless HeatmapDialog using Qt events and an independent seeded reference
GameEngine. CTest: `stage10_heatmap_gui`.

| Case | Checks | Scope |
|---|---:|---|
| stage10.live_inspector | 37,087 | Both observations, all three maps, selected target, colour difference, before/after scores through 32 rounds, close/reopen and restart. |
| stage10.availability | 3 | Disabled during deployment and Medium battle. |
| Total | 37,090 | Zero failures on the verification host. |

Optional `--snapshot PATH` adds two checks (image capture and existence of
a captured hit-supporting decision). Counts can vary with standard-library
random mapping. No inspection of MainWindow's private engine occurs.

### Stage 10a localization regression

The `battleships_i18n_tests` executable checks the production embedded XML
catalogs and real GUI. It isolates QSettings in a temporary directory.

| Case | Checks | Scope |
|---|---:|---|
| stage10a.catalogs_and_preferences | 670 | Catalog consistency, all 164 IDs, Turkish Unicode, placeholders, default and persisted selection. |
| stage10a.live_language | 141 | Live deployment, pending computer turn, battle-log retranslation, unchanged board snapshots and heatmap scores, translated rules and confirmation. |
| Total | 811 | Zero failures on the verification host. |

The optional `--snapshot PATH` argument captures the real Turkish combat
window and adds one image-save assertion. Run the GUI with QT_QPA_PLATFORM=offscreen
on a system without a display. CTest entry: `stage10a_i18n_gui`.

### Stage 11 benchmark and management

`stage11_benchmark_smoke` runs the standalone benchmark with eight paired
seeds per matchup (48 full games) and eight identical target fleets per
strategy (24 solo trials). It fails on illegal shots, unfinished matches
or incorrect outcome totals; timings and winning rates are not assertions.

`stage11_management` exercises the production persistence layer and
offscreen widgets, with all settings/history isolated to a temporary directory.

| Case | Checks | Scope |
|---|---:|---|
| stage11.session_roundtrip | 123 | Partial deployment, active game, RNG streams, history replay, rejected corrupt/illegal input, same-fleet restart. |
| stage11.history | 114 | Finished save, outcomes, counts, duplicate prevention, write lock and malformed history preservation. |
| stage11.live_management | 78 | Pending AI turn restored exactly once, consistent next move, heatmap decision, restart confirmation and cancellation. |
| stage11.file_menus | 4 | Actual Save and Resume file dialogs and deployment round trip. |
| stage11.completed_gui | 16 | Actual winning shot, saved preference, deduplicated history and Turkish statistics dialog. |
| Total | 335 | Zero failures on the verification host. |

Optional `--snapshot PATH` adds one assertion for saving a real history
dialog screenshot.

### GUI smoke

The retained `stage02_smoke` CTest case is registered when BATTLESHIPS_BUILD_GUI
is ON. It starts the GUI on the offscreen platform, checks the window and menus (including the now enabled New Game action)
and triggers Exit. It is separate from the engine regression count.

## Running the tests

Run the regression executable with no arguments for all cases, or use
`--suite stage03`, `--suite stage04`, `--suite stage05`, `--suite stage07`, `--suite stage08`, `--suite stage09`, `--suite stage10`, `--list` or `--help`.

```sh
ctest --test-dir build-debug --output-on-failure
ctest --test-dir build-release --output-on-failure
ctest --test-dir build-debug -R '^stage10_' --output-on-failure
```

For multi-config generators, add `-C Debug` or `-C Release`.
See the root README for full/independent build instructions and
`docs/stage11-verification.md` for recorded outcomes.

## Stage 12 — audiovisual presentation

Run `ctest --test-dir build-debug -R '^stage12_audiovisual$' --output-on-failure`.
The actual GUI library is exercised with Qt's offscreen platform: embedded
PNG/WAV resources, bounded nonblocking effects, mute and cancellation,
persistent preferences, identical seeded matches with animation on/off,
and final reveal/result animation. The cue-request signal tests audio
routing without requiring physical sound output. Physical playback still
requires a listening test on a real Windows or Linux desktop.

The test executable accepts `--snapshot PATH` to capture the real battle
window after transient animation settles.

## Stage 12 maintenance update — compact layout and credits

`ctest --test-dir build-debug -R stage12a_layout --output-on-failure`
exercises English and Turkish on a 624 × 400 client, a larger 1100 × 740
client, real deployment, shooting, heatmap/history/settings/rules, and the
actual About dialog. The optional `--vga` verifies an actual 640 × 480
virtual Qt screen, including frame containment and both grid sizes.
The test also accepts `--snapshot-prefix PATH` for real UI previews.
