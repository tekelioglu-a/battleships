# Stage 8 verification — v0.8.0 (20 December 2026)

## Baseline and scope

- Input: Battleships_Stage07_v0.7.0_Source(1).zip.
- SHA-256: 4a5c18ca050b5318742daf9295b524288a07b2cf008a17a66eebeb99b9729681
- All ten production core files are preserved byte for byte (independent
  comparison against the uploaded archive). The GUI board's documentation
  clarifies the engine-authorized final reveal; painting code is unchanged.
- New AI files: src/ai/computerstrategy.h, randomstrategy.h, randomstrategy.cpp.
- Only removed file: src/ai/.gitkeep (obsolete because the directory now
  contains tracked C++ files). Existing Git metadata is not supplied or modified.

## Native verification environment

Debian GNU/Linux 13 x86-64; GCC 14.2.0; CMake 3.31.6; Qt 6.8.2.
Qt and CMake were available in a separately installed verification sysroot.
Independent CMake Debug and Release builds used -Wall -Wextra -Wpedantic
-Werror. Qt discovery reported optional XKB development metadata missing;
configuration, compilation and the offscreen tests completed successfully.

## Complete Qt builds and CTest

| CTest entry | Debug | Release |
|---|---|---|
| stage03_core | PASS | PASS |
| stage04_rules | PASS | PASS |
| stage05_exhaustive | PASS | PASS |
| stage07_deployment_core | PASS | PASS |
| stage08_combat_core | PASS | PASS |
| stage06_boards | PASS | PASS |
| stage07_deployment_gui | PASS | PASS |
| stage08_combat_gui | PASS | PASS |
| stage02_smoke | PASS | PASS |
| Total | 9/9 | 9/9 |

Qt graphical tests use the production QWidget library and
QT_QPA_PLATFORM=offscreen, not a mock window. Stage 8 GUI tests verify the
displayed state of all 200 squares after each accepted move. The optional
snapshot run produced the actual battle window after 20 accepted moves.
The screenshot illustrates a deliberately ship-first human test scenario
and is not an image mock-up.

| Regression component | Named cases | Checks | Failures |
|---|---:|---:|---:|
| Retained headless engine suites | 21 | 15,901,102 | 0 |
| Stage 8 headless strategy and game | 2 | 254,715 | 0 |
| Stage 6 board GUI | 4 | 2,959 | 0 |
| Stage 7 deployment GUI | 3 | 1,501 | 0 |
| Stage 8 combat GUI | 3 | 49,648 | 0 |
| Total, excluding separate smoke | 33 | 16,209,925 | 0 |

The image capture adds one further assertion only when requested.
Counts are observations on this host, not a universal guarantee; random
mapping may differ among standard libraries. Existing Stage 7 manual
confirmation expectations were adapted because enemy firing now becomes
active at confirmation; the same count of prior checks is retained. All
original rules/placement regression source bodies are preserved.

## Independent source graph

A fresh isolated source tree contained CMakeLists.txt, src/core, src/ai and
the five headless test suites with common harness/fixtures. No src/gui,
src/main.cpp, graphical tests or resources were copied.

- BATTLESHIPS_BUILD_GUI=OFF, Debug: clean build and 5/5 CTest passes.
- BATTLESHIPS_BUILD_GUI=OFF, Release: clean build and 5/5 CTest passes.
- ldd on the isolated Release test executable: only standard system/C++
  libraries; no Qt dynamic dependencies.
- Native Debug and Release executables have executable permissions.
- No built executables, SDK packages, build trees, repository internals,
  or test screenshots are included inside the cumulative source ZIP.

## Stage 8 acceptance coverage

- All 100 possible sole legal targets and exhausted masks checked.
- 128 complete 100-cell random selections, differing prior results with
  the same unshot mask, and 64 seeded complete engine games checked.
- Real GUI human victory and real GUI computer victory.
- Player-first alternation, no repeated/out-of-turn shots, read-only
  owner board, hidden enemy fleet before victory, authorized final reveal.
- Accepted move chronology and remaining ship counts checked throughout.
- No retaliation on a winning shot; no moves accepted after game over.
- Cancel restart while waiting for AI: old deadline passes without firing,
  then exactly one response resumes.
- Accept restart or close while waiting: no stale computer turn.
- Both old deployment and board-rendering regression suites retained.

## Limitations

Native Windows (MinGW/MSVC) and Ubuntu 24.04 desktop builds have not been
executed in this environment. The target is portable Qt 6.2+ / C++17,
but those platform builds and physical desktop interaction should be
verified on the intended kits before considering Stage 8 cross-platform
acceptance complete. Offscreen testing does not cover every native window
manager, DPI, visual theme or hardware input configuration. Tests cover
finite defined cases and do not formally prove all possible game histories.
No new sanitizer campaign was performed for this stage. Medium/Hard AI,
difficulty selection and save/resume were deliberately not implemented.

## Restore/update instructions

Extract the cumulative ZIP over the existing working tree, preserving your
.git directory, original SRS and Git settings. Remove src/ai/.gitkeep if
present from Stage 7. Reconfigure clean Debug and Release CMake directories
and run ctest --output-on-failure in both. No remote Git operations were made.
