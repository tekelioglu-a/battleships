# Stage 11 verification — v0.11.0 (20 December 2026)

## Authoritative baseline

Battleships_Stage10a_v0.10.1_Source(1).zip
SHA-256: ba60458d2b3ab8b06acd8964ebd090f314446ad76abec120f6fdba151a2d18db

All production src/core and src/ai files were compared byte for byte and
match the baseline. Every prior test body is retained; the Stage 10a
catalog-size assertion is adjusted from 132 to 164 IDs to account for the
new text. All 164 IDs referenced in production GUI code exist in both
catalogs, and all catalog IDs are referenced. The GUI difficulty-name
lookup is centralized and shared by the main window and history dialog.
No non-redundant source file was deleted. benchmarks/.gitkeep is obsolete
and removed because the directory now contains real source and results.

## Native verification

Debian GNU/Linux 13 x86-64; GCC 14.2.0, CMake 3.31.6, Qt 6.8.2.
Separate Debug and Release builds with -Wall -Wextra -Wpedantic -Werror.

| CTest entry | Debug | Release |
|---|---|---|
| stage11_benchmark_smoke | PASS | PASS |
| stage03_core | PASS | PASS |
| stage04_rules | PASS | PASS |
| stage05_exhaustive | PASS | PASS |
| stage07_deployment_core | PASS | PASS |
| stage08_combat_core | PASS | PASS |
| stage09_ai | PASS | PASS |
| stage10_probability | PASS | PASS |
| stage06_boards | PASS | PASS |
| stage07_deployment_gui | PASS | PASS |
| stage08_combat_gui | PASS | PASS |
| stage09_difficulty_gui | PASS | PASS |
| stage10_heatmap_gui | PASS | PASS |
| stage10a_i18n_gui | PASS | PASS |
| stage11_management | PASS | PASS |
| stage02_smoke | PASS | PASS |
| Total | 16/16 | 16/16 |

53 named runner cases and 17,052,867 executed assertions per configuration,
zero failures, excluding the benchmark smoke and application smoke tests.
The 5 new management cases account for 335 checks. The expanded existing
catalog check adds 128 assertions (four per additional message ID).
The optional screenshot run adds one image-save assertion and passed.

## Isolated source graph

A separate copied source tree contained CMakeLists.txt, src/core, src/ai,
benchmarks/ai_benchmark.cpp and the seven headless regression suites with
shared harness and fixtures. It did not contain src/gui, src/persistence,
src/main.cpp, translations or any GUI tests. BATTLESHIPS_BUILD_GUI=OFF
compiled and passed 8/8 CTest entries in both Debug and Release. ldd
confirmed the benchmark and regression executables link only the standard
C++ runtime and system libraries; no Qt dependency. Built executables have
executable permissions; the source archive contains no build artifacts.

## New verification

- Save and resume incomplete deployment, battle awaiting the computer turn,
  and completed game. Compare both fleet placements and board cell states,
  phase/winner/turn, every accepted shot outcome, full RNG state and ID.
- Reject malformed JSON, wrong schema, phase mismatch, invalid ID/difficulty,
  bad RNG input, incomplete/illegal geometry, out-of-range/fractional
  coordinate, wrong attacker and repeated shots. Failed saves and corrupt
  history are handled without replacing the valid live game.
- Pending AI turn is restored into a second actual MainWindow; both windows
  make the same next accepted computer shot, with matching ensuing RNG
  and game history. Last Hard AI decision survives replay.
- Actual Save/Resume file choosers round-trip a complete deployment.
  Restart confirmation/cancellation preserves the prior game or resets both
  fleets with zero accepted shots and a new identity as appropriate.
- Actual winning human shot triggers persistent history recording, and
  reopening the same finished save does not duplicate the match ID.
  Separate local file locking and corruption protection are exercised.
- Existing QSettings language and new difficulty preferences persist.
  Loaded match difficulty is independent of the preferred default.
  Real Turkish history/statistics dialog rendered and captured from the
  program using a deterministic synthetic one-game fixture.
- Full independent Release benchmark completed 6,000 side-balanced
  computer-vs-computer games and 3,000 solo trials, all legal and complete,
  with 751,030 timed strategy decisions. Results and analysis included in
  benchmarks/stage11_results.csv and docs/stage11-benchmark-report.md.

## Limitations and decisions

Native Windows/Ubuntu 24.04 desktop runs, native file-dialog behavior,
themes and DPI remain to be verified on the target systems; Qt 6.2 is the
intended minimum, not tested here. Missing optional XKB development metadata
and expected Qt offscreen plugin informational warnings did not prevent
compilation or tests.

The benchmark is a separate standard C++ executable rather than a GUI
simulation. Timing varies with CPU, compiler, scheduling and measurement
overhead. The balanced experiment uses the project fleet generator, not
every possible adversarial layout. Win rate is not a guarantee. No AI
algorithm was changed or machine-learning method added.

Save/resume uses versioned explicit JSON files, not automatic crash saves.
Textual MT19937 state portability can depend on the standard library; the
loader rejects incompatible state. Reproduction of the random distribution
across different toolchains is not guaranteed. The saved file contains both
fleets and is not authenticated or anti-cheat storage. A resumed match uses
its own saved level, whereas preference persistence is triggered by explicit
difficulty choice. Transient widgets are not saved; the pending timer uses
a fresh normal delay. Restart creates an independent attempt but reuses both
fleet layouts and continues RNG streams. History counts completed attempts
only, deduplicated by ID; no history reset/delete feature was requested.
The history/save JSON inputs are bounded at 8 MiB.

## Update procedure

Extract the cumulative source ZIP over the already committed Stage 10a
working tree; preserve the existing .git directory, .gitattributes and SRS.
Delete the redundant benchmarks/.gitkeep if it remains after extraction.
Reconfigure and rebuild Debug and Release with the appropriate Qt 6 kit.
Run all CTest entries. The standalone benchmark target is available in
Qt Creator or from the terminal and requires no display or Qt at runtime.
No remote Git operations have been performed.
