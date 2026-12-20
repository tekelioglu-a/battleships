# Naval Battle (battleships)

Stage 5 — Automated testing | Version 0.5.0

An original cross-platform desktop naval strategy game developed in C++17,
Qt 6 Widgets and CMake, with one human player versus the computer.

## Stage 5 scope

The Stage 4 standard C++ game engine is unchanged. Stage 5 consolidates the
Stage 3 and Stage 4 tests and adds seven systematic regression cases. A single
headless executable, `battleships_regression_tests`, runs all 18 named cases,
or one selected suite. The common test harness keeps checks active in Release,
reports failed expressions with file and line, and returns a nonzero exit
status on failure.

The new cases exhaustively enumerate individual placements for all five ship
types and orientations on the board and a one-cell border, every ordered pair
of legal individual placements, and every possible segment-hit order for a
single ship at every legal placement. They also exercise complete-fleet
placement permutations, both sides' victory orders, representative extreme and
invalid inputs, and 32 deterministic varied-layout model games.

The GUI is still the Stage 2 window with updated stage labels. Interactive
deployment, graphical boards and the computer strategy remain later stages.
These are rules tests, not AI performance benchmarks.

The proposed minimum versions remain Qt 6.2, CMake 3.16 and a C++17 compiler.
## Directory structure

```text
CMakeLists.txt
.gitignore
README.md
CHANGELOG.md
src/
  main.cpp
  gui/
    mainwindow.h
    mainwindow.cpp
  core/
    coordinate.h
    types.h
    ship.h
    ship.cpp
    board.h
    board.cpp
    gameengine.h
    gameengine.cpp
  ai/           # Stage 8 onward: computer strategies
  persistence/  # Stage 12: save/resume
resources/
tests/
  test_support.h / .cpp
  test_fixtures.h / .cpp
  regression_main.cpp
  stage03_core_tests.cpp
  stage04_rules_tests.cpp
  stage05_exhaustive_tests.cpp
  README.md
benchmarks/
docs/
```

Empty planned directories contain .gitkeep so Git preserves them.
The earlier obsolete `src/core/.gitkeep` remains absent.
The existing Stage 1 SRS is unchanged and remains the governing specification.

## Updating an existing project

The Stage 5 source ZIP is cumulative and includes the existing game engine
and Stage 2 application. Extract it into your existing project directory (e.g.
`C:\QtProjects\battleships`), keeping your .git directory, .gitattributes
and SRS. Stage 5 removes no tracked source files; the obsolete `src/core/.gitkeep`
should already have been removed in Stage 3. Do not remove the other
placeholders: they preserve future directories.

Reconfigure CMake after updating. The old standalone test targets
`battleships_core_tests` and `battleships_rules_tests` have been replaced by
the unified runner; stale copies in old build directories may be removed.
The CTest names `stage03_core` and `stage04_rules` remain available.

## Windows — Qt Creator (recommended)

1. Open the root `CMakeLists.txt` using File > Open File or Project.
2. Select a Desktop Qt 6 kit matching its installed MinGW or MSVC compiler.
3. Configure an out-of-source build directory (the default
   BATTLESHIPS_BUILD_GUI=ON and BUILD_TESTING=ON build the GUI and regression executable).
4. Choose the Debug or Release build configuration and press Ctrl+B.
5. Select the `battleships` runnable target and press Ctrl+R to see the window.
6. Select and run `battleships_regression_tests` to execute all engine tests.
   In the run configuration, optionally add `--suite stage05` to run only Stage 5.

Keep Debug and Release build directories/configurations independent. The
Qt Creator kit supplies the Qt location and compiler environment. Do not
mix Qt libraries built for different compiler toolchains.

For a command-line MinGW/Ninja build, enter the environment for your matching
Qt kit and replace the example path with your actual installed Qt location:

```bat
cmake -S . -B build-debug -G Ninja -DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\mingw_64" -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug
ctest --test-dir build-debug --output-on-failure
build-debug\battleships.exe
cmake -S . -B build-release -G Ninja -DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\mingw_64" -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
ctest --test-dir build-release --output-on-failure
```

For MSVC with a Visual Studio generator, select the matching MSVC Qt kit
(not the MinGW path). Multi-configuration generators use
`cmake --build build --config Debug` or `--config Release`, with
`ctest --test-dir build -C Debug --output-on-failure` or `-C Release`.
The executable is typically in the configuration subdirectory. The Qt DLLs
must be available via the matching kit environment.

## Ubuntu Linux — full desktop build

Install development prerequisites if not already installed:

```sh
sudo apt update
sudo apt install build-essential cmake qt6-base-dev
```

From the project root:

```sh
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug --parallel
ctest --test-dir build-debug --output-on-failure
./build-debug/battleships

cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
./build-release/battleships
```

The GUI must be launched in a graphical desktop session. The registered GUI
smoke test uses QT_QPA_PLATFORM=offscreen and does not require a display.
Qt Creator may also be used with a suitable desktop kit. If needed set
CMAKE_PREFIX_PATH to the correct separately installed Qt SDK.

## Independent model builds (no Qt SDK or GUI required)

To build only the standard C++ library and its tests with CMake:

```sh
cmake -S . -B build-core-debug -DBATTLESHIPS_BUILD_GUI=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build-core-debug --parallel
ctest --test-dir build-core-debug --output-on-failure

cmake -S . -B build-core-release -DBATTLESHIPS_BUILD_GUI=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-core-release --parallel
ctest --test-dir build-core-release --output-on-failure
```

The headless option omits Qt discovery, the desktop executable, and GUI tests.
On multi-config generators use `--config Debug`/Release and `ctest -C Debug`/
Release.

For a Linux host with GCC but no CMake, compile the exact same core and test
sources directly. Use independent Debug and Release output directories:

```sh
mkdir -p build-core-debug build-core-release
sources="src/core/ship.cpp src/core/board.cpp src/core/gameengine.cpp tests/test_support.cpp tests/test_fixtures.cpp tests/regression_main.cpp tests/stage03_core_tests.cpp tests/stage04_rules_tests.cpp tests/stage05_exhaustive_tests.cpp"
g++ -std=c++17 -O0 -g -Wall -Wextra -Wpedantic -I src/core $sources -o build-core-debug/battleships_regression_tests
./build-core-debug/battleships_regression_tests
g++ -std=c++17 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -I src/core $sources -o build-core-release/battleships_regression_tests
./build-core-release/battleships_regression_tests
```

Observed summary on the GCC 14.2.0 verification host, for Debug, Release
and AddressSanitizer/UndefinedBehaviorSanitizer:

```text
Regression summary: 18 cases, 0 failed cases, 15436323 checks, 0 failures
```

To select just the new suite, list tests, or show command help:

```sh
./build-core-debug/battleships_regression_tests --suite stage05
./build-core-debug/battleships_regression_tests --list
./build-core-debug/battleships_regression_tests --help
ctest --test-dir build-core-debug -R '^stage05_exhaustive$' --output-on-failure
```

See `tests/README.md` for the complete suite inventory.

## Stage 5 acceptance checks

| Coverage | Expected result |
|---|---|
| Earlier tests | All five Stage 3 and six Stage 4 cases pass. |
| Individual deployment | 760 valid and 680 invalid candidate input combinations per enumeration, checked via Board and both engine owners. |
| Ordered legal-placement pairs | All 577,600 pairs correctly classified; duplicate and overlapping ships rejected without mutation. |
| Full placement orders | All 120 deployment orders on each of two legal fixture layouts. |
| Sinking | All 20,040 segment-hit permutations, final hit sinks exactly once, repeated shots rejected. |
| Victory | 120 possible ship-sinking orders for each winner; immediate victory and post-game lockout. |
| Model games | 32 seeded varied-layout games with independent expected states checked throughout. |
| Failure handling | Deliberate faults cause failures and a nonzero exit status; assertions remain enabled with NDEBUG. |
| Application regression | Retained stage02_smoke checks the Qt application when the GUI is enabled. |

Exhaustiveness applies to the finite individual-placement and two-placement
domains specified above; representative invalid enum/integer values and
selected complete-fleet layouts are tested, not every possible integer or
five-ship arrangement.

Verification of the core was completed using independent GCC builds on Debian
Linux. The full Qt/CMake/CTest builds on Windows and Ubuntu remain to be
verified in the target environments. Refer to
`docs/stage05-verification.md` for the actual results and limitations.

## Git workflow

After building, testing and approving the version in your existing repository:

```sh
git status
git add -A
git diff --cached --stat
git diff --cached --check
git commit -m "Stage 05: Consolidate and expand engine regression tests"
```

Use double quotes in Windows Command Prompt. If the existing repository is
configured with origin/main, use your normal push procedure. No remote commit
or push is made by the supplied ZIP.

## Learning guides

- `docs/stage05-learning-guide.md`: test architecture, exhaustive enumeration,
  independent oracles, deterministic fixtures and regression workflow.
- `docs/stage05-verification.md`: current verification report.
- `docs/stage04-learning-guide.md`: combat, state transitions, shot marks,
  history, protected targeting view and a complete headless example.
- `docs/stage04-verification.md`: historical Stage 4 verification report.
- `docs/stage03-learning-guide.md`: model, classes, encapsulation, enum classes,
  std::array, std::optional, coordinate validation and examples.
- `docs/stage02-learning-guide.md`: historical GUI/CMake introduction.
- `docs/stage03-verification.md`: historical Stage 3 verification report.
- `docs/stage02-verification.md`: historical Stage 2 report.
