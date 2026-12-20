# Stage 7 — Verification record

Version 0.7.0 | 20 December 2026

## Authoritative baseline

Battleships_Stage06_v0.6.0_Source(1).zip, SHA-256:

1f21ee0a52b35d6462c7293ce60702cc58748a8d75aeff6b3cbaa61c929c90d1

The previous strict Board/GameEngine placement and combat methods are
preserved. Stage 7 adds Board::removeShip, GameEngine placement-edit/removal/
automatic deployment APIs and the separate fleet generator. The original
Stage 3–5 test case implementations, fixtures and test runner checks are
unchanged. The test selector registers the new deployment suite. The Stage 6
widget/snapshot/geometry tests retain their existing checks; their MainWindow
test now expects a real empty live game instead of the demonstration. The
Stage 2 smoke test expects New Game to be enabled. Shared GUI test helper
functions were extracted into one header.

Obsolete fixed demonstration layouts, shot sequence and sample-generator
function were removed from MainWindow. No tracked files were deleted.

## Executed native builds

- Debian GNU/Linux 13 x86-64, GCC 14.2.0.
- CMake/CTest 3.31.6 and Qt 6.8.2, isolated toolchain extracted during Stage 6.
- Independent full Debug and Release build directories, both with
  -Wall -Wextra -Wpedantic -Werror. No compiler diagnostics.
- Offscreen Qt platform for GUI tests. CMake reported XKB development support
  as an optional missing dependency in the isolated toolchain; full builds
  succeeded. Offscreen plugin printed harmless
  "This plugin does not support propagateSizeHints()" during the real modal
  confirmation tests. No actual test failure occurred.

| CTest entry | Debug | Release |
|---|---|---|
| stage03_core | PASS | PASS |
| stage04_rules | PASS | PASS |
| stage05_exhaustive | PASS | PASS |
| stage07_deployment_core | PASS | PASS |
| stage06_boards | PASS | PASS |
| stage07_deployment_gui | PASS | PASS |
| stage02_smoke | PASS | PASS |
| Total | 7/7 | 7/7 |

Observed full CTest times: 21.80 s Debug, 0.59 s Release.

| Regression group | Cases | Checks per build | Failures |
|---|---:|---:|---:|
| Stage 3–5 engine | 18 | 15,436,323 | 0 |
| Stage 7 engine | 3 | 464,779 | 0 |
| Stage 6 GUI | 4 | 2,959 | 0 |
| Stage 7 GUI | 3 | 1,501 | 0 |
| Total numbered checks | 28 | 15,905,562 | 0 |

The earlier Stage 2 smoke case also passes but does not report an assertion count.

## Stage 7 details

| Case | Checks |
|---|---:|
| stage07.reposition_candidates | 374,413 |
| stage07.editing_lifecycle | 161 |
| stage07.generated_fleets | 90,205 |
| stage07.preview_reposition | 242 |
| stage07.manual_confirmation | 637 |
| stage07.automatic_reset | 622 |

- 2,880 existing-ship edit candidates across two independent complete fixture
  fleets, both orientations, five identities and origins on the board plus
  the one-cell halo: 1,200 legal, 320 overlapping another ship, 1,360 out of
  bounds. Every attempt checked preview non-mutation and exact result geometry
  including failure preservation, other owner and phase.
- 256 seeded games generated 512 complete randomized fleets (two owners).
  All had the five required identities, correct lengths, 17 disjoint occupied
  squares, no shot marks and in-bounds geometry; 512 distinct geometry
  signatures were observed on this verification host.
- GUI tests verify real hover/click dispatch, rotation and pixel differences
  between valid/invalid proposals, no mutation on hover/rotation or failure,
  automatic replacement, incomplete/full start gates, lock after confirmation,
  hidden opponent, remove/re-place, cancel and accept New Game.
- Release Stage 7 GUI tests additionally passed with QT_SCALE_FACTOR=1.5.
- A separate real Debug GUI run with --snapshot PATH passed 1,502 checks
  (one extra image-save check). Its 1100 × 740 image was visually inspected:
  two labelled, square-cell boards, fleet controls, five own placed ships,
  unknown enemy view, and a red clipped invalid preview at J10.

## Independent core and sanitizers

A separate source tree contained CMakeLists.txt, src/core, and only the
headless test sources. The GUI directory, desktop entry point and graphical
test sources were absent. BATTLESHIPS_BUILD_GUI=OFF configured and built in
independent Debug and Release directories with -Werror; all four headless
CTest entries passed (21.38 s Debug, 0.44 s Release). ldd showed no Qt linkage.

The entire isolated engine suite also passed in an independent AddressSanitizer
and UndefinedBehaviorSanitizer build, compiled with -O1 -g -D_GLIBCXX_ASSERTIONS
-fsanitize=address,undefined -fno-omit-frame-pointer. Its full result:

    Regression summary: 21 cases, 0 failed cases, 15901102 checks, 0 failures

ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1
were set. No sanitizer diagnostics occurred. LeakSanitizer was disabled due to
the known host limitations; GUI sanitizer testing was not conducted.

## Scope and limitations

- All Stage 7 requirements are implemented: manual placement, selection,
  orientation rotation, valid/invalid placement previews, atomic movement,
  removal, clearing, complete automatic deployment, and confirmation. The
  automatic action intentionally replaces the whole fleet; rotation does not
  mutate a deployed ship until a valid click commits the new orientation.
- The human's Start Battle action calls the real engine after automatically
  deploying the computer fleet. It locks both sides' geometry and the human
  is granted first turn. Shooting and the computer strategy are Stage 8;
  the game window explicitly indicates this boundary.
- The generated layouts use randomized finite backtracking, not a uniformly
  distributed sampler over all possible complete fleets. Fixed-seed exact
  shuffle order is not promised across C++ standard-library implementations.
- The 2,880 cases exhaust the specified two-fixture edit domain, not every
  possible full-fleet layout or every integer input.
- Native Windows 11 and Ubuntu 24.04 desktop builds remain to be verified;
  the actual tested Linux OS was Debian. Qt 6.2 remains the declared minimum;
  tests used Qt 6.8.2. Physical mouse/keyboard and native platform theme checks
  remain pending. Offscreen tests are not a substitute for desktop acceptance.
- The new documented minimum window dimensions are 740 × 540 logical pixels
  to fit the new deployment controls. No remote repository was modified.
