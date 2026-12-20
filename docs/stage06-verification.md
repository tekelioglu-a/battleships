# Stage 6 — Verification record

Version 0.6.0 | 20 December 2026

## Baseline

The attached Battleships_Stage05_v0.5.0_Source(1).zip is the authoritative
baseline. SHA-256:

605ea21ab970fc3d219a9d17aafc367292da8ed807240f471f01135ea9dceaf5

All eight production core files, the desktop entry point src/main.cpp, and
the earlier engine regression source files are byte-identical to the baseline.
The central placeholder has been replaced by two BoardWidget instances.
No tracked source files were removed. The sample layouts and fixed shot
sequence in MainWindow are Stage 6 demonstration code to be replaced
by the actual interactive setup/controller in Stage 7/8.

## Executed environments

- Native x86-64 Debian GNU/Linux 13 host with GCC 14.2.0.
- CMake/CTest 3.31.6; Qt 6.8.2, including development headers and moc.
- Verified Debian package metadata and packages were retrieved using trusted
  TLS certificates and the signed repository. The tools were extracted
  to an isolated local dependency directory, not installed globally.
- Separate full Debug and Release CMake build directories; Debug used
  -Wall -Wextra -Wpedantic, Release added -Werror. No compiler warnings.
- Qt offscreen platform for GUI tests (software-rendered Widgets).
- The XKB development package was not available in the extracted toolchain
  and CMake reported it as an optional missing dependency; configuration,
  compilation, linking and all tests succeeded.

## Full application CTest results

| CTest entry | Debug | Release |
|---|---|---|
| stage03_core | PASS | PASS |
| stage04_rules | PASS | PASS |
| stage05_exhaustive | PASS | PASS |
| stage06_boards | PASS | PASS |
| stage02_smoke | PASS | PASS |
| Total | 5/5 | 5/5 |

Measured CTest run times on this host: 18.35 s Debug, 0.46 s Release.
All 18 retained core cases execute 15,436,323 checks per configuration,
with zero failures.

Graphical regression totals in each full configuration:

| Case | Checks | Failures |
|---|---:|---:|
| stage06.geometry | 2,581 | 0 |
| stage06.mouse_signals | 206 | 0 |
| stage06.snapshots_rendering | 144 | 0 |
| stage06.application_window | 28 | 0 |
| Total | 2,959 | 0 |

The graphical test executable passed independently in Debug and Release.
A further Release run at QT_SCALE_FACTOR=1.5 passed the same 2,959 checks.
An additional Debug run with --snapshot PATH produced a real 1000 × 620
Qt offscreen rendering and passed 2,960 checks (one extra image save check).
The image was visually inspected: both grids were square and labelled correctly,
all five own hulls visible, the two shot-symbol types distinct, and the opponent
render showed only observed states and one sunk hull.

## Source-graph isolation

A separate source tree held only CMakeLists.txt, src/core and the retained
headless test sources. The GUI directory, desktop main and GUI test source
were absent. CMake configured with BATTLESHIPS_BUILD_GUI=OFF, built and passed
all three headless CTest entries in independent Debug and Release directories.
ldd showed no Qt dependencies in either regression executable. All built
executables had Linux executable permission. No binaries or toolchain packages
are included in the source archive.

## Functional scope and outstanding checks

- GR-02, UI-01, UI-02 and the applicable portion of UI-11 are addressed by the
  labelled, side-by-side snapshot widgets and resize behavior.
- Mouse handling is coordinate inspection only, not actual deployment or firing.
  New Game remains disabled. Stage 7 and 8 will connect these events to game
  actions, and eventually support additional input/accessibility functions.
- The engine and newly displayed opponent snapshots do not expose unhit ships.
  Tests compared actual rendered images of different hidden fleets and verified
  that reusing an owner widget in target mode clears old geometry.
- Native Windows and target Ubuntu Linux 24.04 Qt builds were not executed.
  Physical-display interaction, keyboard navigation, native themes and manual
  desktop verification are not established by offscreen testing alone.
- Qt 6.2 is the existing minimum in CMake; actual verification used Qt 6.8.2.
  No new sanitizer campaign was run for Stage 6; see Stage 5 for core sanitizer
  verification.

The source package is cumulative and requires normal target-platform verification
before acceptance. No remote repository was changed.
