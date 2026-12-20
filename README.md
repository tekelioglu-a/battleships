# Naval Battle (battleships)

Stage 7 — Human fleet deployment | Version 0.7.0

An original cross-platform desktop naval strategy game developed in C++17,
Qt 6 Widgets and CMake, with one human player versus the computer.

## Stage 7 scope

The Stage 6 demonstration is replaced with an actual empty game, owned by
MainWindow. The reusable graphical board widgets still receive detached owner
and sanitized targeting snapshots. The human can select from five distinct
ship identities, rotate a proposed placement, move the pointer for validated
green/+ or red/! previews, and click a valid starting square. Invalid moves
never change the old fleet arrangement.

Previously placed identities may be selected to reposition or remove them.
Automatic placement replaces the whole human fleet with a randomized legal
arrangement; Clear fleet returns all ships to the selection list. The Start
Battle button becomes enabled only when all five human ships are placed.
Confirming by clicking Start Battle creates the hidden computer fleet using
the same automatic algorithm and invokes the original GameEngine::startBattle.
The engine enters Battle with the human first and all placement controls lock.

This increment is intentionally not a playable battle yet. No firing actions
or computer attack strategy are connected; those arrive in Stage 8. Game >
New Game is now enabled, and asks before discarding a partial or confirmed
fleet. The previous fixed sample fleet and shot demonstration code is removed.

Core additions provide atomic place-or-move, removal and complete randomized
fleet generation. Existing placement/duplicate rules, combat rules, original
engine test cases and targeting secrecy are retained. Stage 7 adds an engine
test suite and a separate deployment GUI test executable.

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
    boardwidget.h
    boardwidget.cpp
  core/
    coordinate.h
    types.h
    ship.h
    ship.cpp
    board.h
    board.cpp
    gameengine.h
    gameengine.cpp
    fleetdeployment.h
    fleetdeployment.cpp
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
  stage06_board_tests.cpp
  gui_test_support.h
  stage07_deployment_core_tests.cpp
  stage07_deployment_gui_tests.cpp
  README.md
benchmarks/
docs/
```

Empty planned directories contain .gitkeep so Git preserves them.
The earlier obsolete `src/core/.gitkeep` remains absent.
The existing Stage 1 SRS is unchanged and remains the governing specification.

## Updating an existing project

The Stage 7 source ZIP is cumulative and includes the existing game engine
and Stage 2 application. Extract it into your existing project directory (e.g.
`C:\QtProjects\battleships`), keeping your .git directory, .gitattributes
and SRS. Stage 7 removes no tracked source files; the obsolete `src/core/.gitkeep`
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
   BATTLESHIPS_BUILD_GUI=ON and BUILD_TESTING=ON build the GUI, engine regression and graphical regression executables).
4. Choose the Debug or Release build configuration and press Ctrl+B.
5. Select the `battleships` runnable target and press Ctrl+R to deploy your fleet.
   Select a ship, hover to preview, rotate using the button or R, and click the
   intended first square. To move a ship, select its Placed entry and choose
   a new valid position. Remove ship returns it to the undeployed fleet.
   Auto-place fleet replaces all placements. Start Battle confirms the fleet.
6. Select and run `battleships_regression_tests` to execute all engine tests.
   In the run configuration, optionally add `--suite stage07` to run only
   the Stage 7 core suite.
7. Run `battleships_board_tests` and `battleships_deployment_tests`, or use
   CTest to run all seven registered tests (GUI tests use the offscreen platform).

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
sources="src/core/ship.cpp src/core/board.cpp src/core/gameengine.cpp src/core/fleetdeployment.cpp tests/test_support.cpp tests/test_fixtures.cpp tests/regression_main.cpp tests/stage03_core_tests.cpp tests/stage04_rules_tests.cpp tests/stage05_exhaustive_tests.cpp tests/stage07_deployment_core_tests.cpp"
g++ -std=c++17 -O0 -g -Wall -Wextra -Wpedantic -I src/core $sources -o build-core-debug/battleships_regression_tests
./build-core-debug/battleships_regression_tests
g++ -std=c++17 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -I src/core $sources -o build-core-release/battleships_regression_tests
./build-core-release/battleships_regression_tests
```

Observed summary on the GCC 14.2.0 verification host for Debug and Release:

```text
Regression summary: 21 cases, 0 failed cases, 15901102 checks, 0 failures
```

To select just the new suite, list tests, or show command help:

```sh
./build-core-debug/battleships_regression_tests --suite stage07
./build-core-debug/battleships_regression_tests --list
./build-core-debug/battleships_regression_tests --help
ctest --test-dir build-core-debug -R '^stage07_deployment_core$' --output-on-failure
```

See `tests/README.md` for the complete suite inventory.

## Stage 7 acceptance checks

| Coverage | Observed/required result |
|---|---|
| Manual selection and placement | All five identities selected and placed with correct length/orientation; next undeployed ship selected automatically. |
| Preview | Uses engine validation; green + for valid, red ! for overlap or edge failure; no state mutation. |
| Rotation | R or Rotate changes proposal only until a valid placement click. |
| Reposition/remove | Existing identity may move across its previous cells; invalid edits preserve entire original fleet; removal returns it to list. |
| Automatic placement | Replaces whole fleet with a valid complete five-ship, 17-cell arrangement; no shots. |
| Confirmation | Start Battle enabled only for full human fleet; computer generated behind targeting view; all controls locked after confirmation. |
| New Game | Confirmation before discarding a nonempty or confirmed fleet; cancel keeps layout, accept clears both. |
| Regression | 21 core cases (15,901,102 checks); 4 Stage 6 GUI cases (2,959 checks); 3 Stage 7 GUI cases (1,501 checks); retained smoke. |

Run just the Stage 7 tests:

```sh
ctest --test-dir build-debug -R '^stage07_deployment_' --output-on-failure
```

The graphical test executables can optionally save a preview with their
`--snapshot PATH` argument. This is a test utility, not a game feature. On
Linux, set QT_QPA_PLATFORM=offscreen for direct headless invocation.

Full native Debian Linux Qt CMake Debug and Release builds and all seven CTest
entries passed using Qt 6.8.2 and GCC 14.2.0. The isolated core-only Debug and
Release builds also passed with no GUI source present. Native Windows and
target Ubuntu 24.04 desktop builds and physical-input checks remain pending.
See `docs/stage07-verification.md` for details and limitations.

## Git workflow

After building, testing and approving the version in your existing repository:

```sh
git status
git add -A
git diff --cached --stat
git diff --cached --check
git commit -m "Stage 07: Implement interactive fleet deployment"
```

Use double quotes in Windows Command Prompt. If the existing repository is
configured with origin/main, use your normal push procedure. No remote commit
or push is made by the supplied ZIP.

## Learning guides

- `docs/stage07-learning-guide.md`: transactional placement, previews, random
  backtracking, selection, controller state and confirmation.
- `docs/stage07-verification.md`: current verification report.
- `docs/stage06-learning-guide.md`: custom widgets, QPainter, layout geometry,
  coordinate conversion, event handling, signals and slots.
- `docs/stage06-verification.md`: historical Stage 6 verification report.
- `docs/stage05-learning-guide.md`: test architecture, exhaustive enumeration,
  independent oracles, deterministic fixtures and regression workflow.
- `docs/stage05-verification.md`: historical Stage 5 verification report.
- `docs/stage04-learning-guide.md`: combat, state transitions, shot marks,
  history, protected targeting view and a complete headless example.
- `docs/stage04-verification.md`: historical Stage 4 verification report.
- `docs/stage03-learning-guide.md`: model, classes, encapsulation, enum classes,
  std::array, std::optional, coordinate validation and examples.
- `docs/stage02-learning-guide.md`: historical GUI/CMake introduction.
- `docs/stage03-verification.md`: historical Stage 3 verification report.
- `docs/stage02-verification.md`: historical Stage 2 report.
