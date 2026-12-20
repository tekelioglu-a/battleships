# Stage 3 — Verification report

Version 0.3.0 | 20 December 2026

## Baseline and scope

Authoritative source: attached Battleships_Stage02_v0.2.0_Source(1).zip.
SHA-256: 2e5db910dd9c839c1c8917451997e5e33245286309bb306ccb96f292b4b6ed07.
The source archive was validated and extracted, not reconstructed.

The development rules supplied in rules10.txt were applied to the new
C++ model, build integration, tests and documentation. The attached Stage 2
source was preserved except for the scoped modifications listed below.

## Native verification

Host: Debian Linux 13, x86-64; GCC 14.2.0; C++17.
No CMake executable or Qt 6 C++ development headers were available.
Native test programs were built directly using GCC, not CMake.

| Configuration | Actual result |
|---|---|
| Native Debug (-O0 -g, _GLIBCXX_ASSERTIONS) | 94,867 checks; 0 failures |
| Native Release (-O3 -DNDEBUG) | 94,867 checks; 0 failures |
| Independent Debug build from source tree without GUI | 94,867 checks; 0 failures |
| Independent Release build from source tree without GUI | 94,867 checks; 0 failures |
| AddressSanitizer + UndefinedBehaviorSanitizer, leak checking disabled | 94,867 checks; 0 failures; no ASan/UBSan diagnostics |

The first combined sanitizer run failed because LeakSanitizer cannot
operate in the traced execution environment. Re-running with
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and
UBSAN_OPTIONS=halt_on_error=1 succeeded. Memory leak detection was therefore
not verified. Do not interpret this as a successful LeakSanitizer test.

Debug and Release used -Wall -Wextra -Wpedantic -Wconversion
-Wsign-conversion -Werror. The two source-isolated builds contained only
src/core/ and tests/stage03_core_tests.cpp, with src/gui/ and src/main.cpp
physically absent. The native executables had executable permissions.
ldd showed only the C/C++ runtime and standard system libraries (no Qt).

## Reproducing actual test builds on Linux

From project root (GCC installed):

```sh
mkdir -p build-core-debug build-core-release
g++ -std=c++17 -O0 -g -D_GLIBCXX_ASSERTIONS -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -I src/core src/core/ship.cpp src/core/board.cpp tests/stage03_core_tests.cpp -o build-core-debug/battleships_core_tests
./build-core-debug/battleships_core_tests

g++ -std=c++17 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -I src/core src/core/ship.cpp src/core/board.cpp tests/stage03_core_tests.cpp -o build-core-release/battleships_core_tests
./build-core-release/battleships_core_tests
```

## Requirements coverage

| Requirement | Stage 3 status |
|---|---|
| GR-01–02, GR-04 | 10 × 10 coordinate model validated. Player-facing label drawing belongs to GUI stage. |
| GR-05–08 | Unique types, specified lengths, consecutive horizontal/vertical geometry, bounds, no overlaps, touching permitted. |
| GR-09–11 | Model exposes placement validation, clear and fleet completeness. Interactive rotation/reposition/deployment and starting the battle remain later work. |
| AR-01–05 | C++17 separation implemented; core directly built without Qt. CMake and actual platform GUI builds remain pending. |
| AT-01, AT-02 | Core geometry, fleet and rejection expectations exercised, including exact boundaries. |
| AT-03 onward | Scope-dependent later functionality or GUI verification pending. |

## Files added in this increment

- src/core/coordinate.h, types.h
- src/core/ship.h, ship.cpp
- src/core/board.h, board.cpp
- tests/stage03_core_tests.cpp
- docs/stage03-learning-guide.md
- docs/stage03-verification.md

## Scoped modifications

- CMakeLists.txt: version 0.3.0, independent core library and tests, optional
  GUI build (enabled by default), GUI-only AUTOMOC, retained smoke test.
- src/gui/mainwindow.cpp and .h: numerical Help values from the shared model,
  stage metadata and relevant documentation, with no new GUI features.
- README.md, CHANGELOG.md and tests/README.md: current instructions.
- src/core/.gitkeep: removed as obsolete; users extracting over Stage 2 should
  remove the file if present. Other placeholder files are intentionally
  retained to preserve future directories.
- Stage 2 source main.cpp, .gitignore and historical docs: unchanged.

## Known limitations and approval gate

| Test | Status |
|---|---|
| Native Linux core, direct GCC Debug and Release | Passed |
| Headless source isolation, direct GCC Debug and Release | Passed |
| CMake configuration/build and CTest execution | Not run: CMake absent |
| Windows native Debug and Release Qt app/core/CTest | Not run: Windows Qt toolchain unavailable |
| Ubuntu native Debug and Release Qt app/core/CTest | Not run: Qt SDK and CMake absent here |
| Interactive GUI/Help/About/Exit regression | Not run: Qt SDK absent |

Windows and Ubuntu use the same model and Qt sources and have no distinct
OS-specific GUI directories. The core is physically independent; the
target-platform GUI acceptance checks remain outstanding. The rule requiring
native Debug and Release builds on both platforms must be completed on the
target systems before accepting the increment. The package is a source-only
candidate; no executables, generated build products or .git directory are
included, and nothing was committed or pushed to the external repository.
