# Stage 4 — Verification report

Version 0.4.0 | 20 December 2026

## Authoritative baseline

Opened and verified the attached Battleships_Stage03_v0.3.0_Source(1).zip.
SHA-256: c2d6c2b6b940593da3a3f0c25482008db37ec3675fe3238980d81176698a9dec.
The attached rules10(1).txt was also reviewed and applied.

No prior project was reconstructed. Stage 3 placement tests and ship
geometry implementation were retained; changes are scoped to combat,
game lifecycle, observations, version/build integration and documentation.

## Native verification (actually executed)

Execution host: Debian Linux 13, x86-64, GCC 14.2.0, C++17.
The Qt development headers and CMake executable were absent. Direct GCC
builds are actual compiler executions, not CMake/CTest runs.

| Build mode | Stage 3 core | Stage 4 rules |
|---|---:|---:|
| Native Debug, isolated core tree | 94,867 / 0 failures | 113,072 / 0 failures |
| Native Release, isolated core tree | 94,867 / 0 failures | 113,072 / 0 failures |
| ASan + UBSan, isolated core tree, leak checking disabled | 94,867 / 0 failures | 113,072 / 0 failures |

All six test executable runs completed successfully, yielding 207,939
assertions across the two suites per configuration. The test programs
were compiled with -Wall -Wextra -Wpedantic -Wconversion
-Wsign-conversion -Werror. Debug uses -O0 -g -D_GLIBCXX_ASSERTIONS;
Release uses -O3 -DNDEBUG. The custom assertion functions remain active
with NDEBUG. Sanitized builds use -O1 -g -D_GLIBCXX_ASSERTIONS,
-fsanitize=address,undefined and -fno-omit-frame-pointer; no sanitizer
diagnostics occurred. The run used ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
and UBSAN_OPTIONS=halt_on_error=1. LeakSanitizer checking was not executed
due to the traced environment limitation demonstrated during Stage 3.

The final source-isolation copy contained only src/core and the two test
translation units, with src/gui and src/main.cpp physically absent.
Native executables had executable permission. ldd on the Release rules
test showed C/C++ and standard system runtime libraries; no Qt dependency.
The default CMake desktop build and the GUI-optional architecture remain
intact, but CMake itself was not available for execution.

## Coverage

- Retained 94,867 Stage 3 assertions, including valid horizontal/vertical
  placement, boundaries, overlap, distinct fleet slots and touching ships.
- New direct Board tests include shot acceptance, water/ship outcomes,
  repeat prevention, partial hits, sinking, invalid coordinates and reset.
- Engine tests enforce both complete fleets, human-first turns and
  deployment/phase rules. Invalid actors, wrong turn, bad coordinates,
  repeated hit/miss/sunk shots and post-victory actions cannot mutate state,
  add history or consume turns.
- Touching ships are unaffected by other ships sinking; no adjacent water
  becomes an artificial miss.
- Sunk ship geometry appears only on the sinking report and confirmed sunk
  list. Two distinct hidden fleets with identical hit observations yield the
  same sanitized view. Ordinary hit reports conceal identity.
- Human and computer victories, accepted shot history, final reveal,
  explicit reset, and maximum-length 199-move game verified.
- 64 shuffled fixture games using test seed 20261220 and an independent
  outcome oracle completed. Observed on this host: 37 human wins and 27
  computer wins. This is regression validation, not a computer AI
  benchmark. Different standard-library shuffle implementations may
  change the observed win distribution and number of assertions.

## Requirements traceability

| Requirement | Stage 4 result |
|---|---|
| GR-01, GR-04–08 | Preserved placement regression. |
| GR-09–11 | Engine gates placement/clear to deployment and both fleets before start. Interactive setup/rotation/random deployment deferred. |
| GR-12–18 | Implemented and verified human first, hit/miss/sunk, turn alternation, invalid/repeat/wrong-turn rejection, immediate victory. |
| GR-19–21 | Engine supplies winner, gated reveal and known sunk geometry without auto-marked neighbors; graphical announcement deferred. |
| GR-22–24 | Engine controls turn and explicit reset. GUI confirmation, fire controls and delayed actions are later work. |
| AR-03, AR-06–08 | Independent synchronous rules engine, const owner board access, sanitized detached targeting view and state/GUI separation. |
| AT-01–11 (core-relevant portions) | Placement, combat, visibility, lifecycle exercised headlessly. GUI portions remain pending. |

## Reproduce direct builds

From the project root with GCC installed:

```sh
mkdir -p build-core-debug build-core-release
for suite in stage03_core stage04_rules; do
  g++ -std=c++17 -O0 -g -D_GLIBCXX_ASSERTIONS -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -I src/core src/core/ship.cpp src/core/board.cpp src/core/gameengine.cpp "tests/${suite}_tests.cpp" -o "build-core-debug/${suite}_tests"
  "build-core-debug/${suite}_tests"
  g++ -std=c++17 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -I src/core src/core/ship.cpp src/core/board.cpp src/core/gameengine.cpp "tests/${suite}_tests.cpp" -o "build-core-release/${suite}_tests"
  "build-core-release/${suite}_tests"
done
```

## Change manifest

Added:
- src/core/gameengine.h, src/core/gameengine.cpp
- tests/stage04_rules_tests.cpp
- docs/stage04-learning-guide.md, docs/stage04-verification.md

Modified:
- src/core/types.h: combat state, outcomes, player and lifecycle types.
- src/core/board.h, src/core/board.cpp: canonical shot marks, combat,
  derived sinking/survival, count, reset and restricted observation view.
- src/core/ship.h: documentation clarifies where damage is derived; no change
  to Ship geometry or Ship implementation.
- src/gui/mainwindow.cpp: stage/version presentation and Rules wording only.
- CMakeLists.txt: version 0.4.0, engine source, new headless test registered.
- README.md, CHANGELOG.md, tests/README.md: current scope/build/test guidance.

Removed: none. The previously removed src/core/.gitkeep stays absent.
Other placeholders remain intentionally. Existing stage03_core test source,
Stage 2 smoke source and historical documentation are unchanged.

## Pending checks before acceptance

| Target | Status |
|---|---|
| Native Linux (Debian host), direct GCC Debug / Release | Passed |
| Independent core-source build with GUI physically absent | Passed |
| Headless ASan / UBSan with leak detection disabled | Passed |
| CMake configuration / build / CTest execution | Not executed, CMake absent |
| Windows 11 native Debug / Release Qt GUI and core builds | Not executed, Windows Qt toolchain unavailable |
| Ubuntu 24.04 LTS native Debug / Release full Qt GUI and CTest | Not executed, target host/Qt SDK unavailable |
| Qt interactive smoke test, Rules/About/Exit | Not executed, Qt SDK unavailable |

A full release acceptance should await target-platform Debug and Release
builds and all registered CTest tests, as required by the supplied rules.
No binaries, build artifacts or .git directory are shipped, and no external
repository was changed or pushed. The project is still not playable through
the GUI; graphical boards, fleet setup and computer opponent are later
increments.
