# Naval Battle (battleships)

Stage 9 — Computer opponent AI | Version 0.9.0

An original cross-platform desktop naval strategy game developed in C++17,
Qt 6 Widgets and CMake, with one human player versus the computer.

## Stage 9 scope

The fully playable Stage 8 game now supports three opponent policies.
Choose **Settings > Difficulty** before selecting Start Battle. Medium is
initially preselected as specified in the Stage 1 requirements; the selection
is retained for New Game and locked once a battle starts. The current
difficulty is visible alongside the turn status.

- Easy: uniformly random selection among all Unknown squares, as before.
- Medium: checkerboard hunt, then priority for orthogonally adjacent targets
  and inferred extensions/bridges of aligned unresolved hits.
- Hard: count compatible horizontal and vertical placements for each
  unsunk ship identity. When compatible placements intersect unresolved hits,
  prioritize these counts; otherwise use total placement coverage. Equal
  scores are sampled uniformly. This is a heuristic, not an exact posterior.

None of the policies can inspect the human fleet or placement RNG. Sunk
geometry and identities are public, but ships may touch; neither smart
strategy excludes squares merely for being adjacent to a sunk vessel.
A shared selector guarantees one legal Unknown coordinate whenever any
remain, including a fallback from zero scores.

Fleet deployment, both graphical boards, accepted shot history, rules,
victory/defeat, final reveal, and the existing 350 ms single-shot computer
timer are preserved. All production core files are unchanged. Saving,
loading and persistent settings remain out of scope.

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
  ai/
    computerstrategy.h
    randomstrategy.h / .cpp
    hunttargetstrategy.h / .cpp
    placementstrategy.h / .cpp
    targetselection.h / .cpp
    difficulty.h / .cpp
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
  stage08_combat_core_tests.cpp
  stage08_combat_gui_tests.cpp  # Shared Stage 8/9 GUI integration tests
  stage09_ai_tests.cpp
  README.md
benchmarks/
docs/
```

Empty planned directories contain .gitkeep so Git preserves them.
The earlier obsolete `src/core/.gitkeep` remains absent.
The existing Stage 1 SRS is unchanged and remains the governing specification.

## Updating an existing project

The Stage 9 source ZIP is cumulative and includes the existing game engine
and Stage 2 application. Extract it into your existing project directory (e.g.
`C:\QtProjects\battleships`), keeping your .git directory, .gitattributes
and SRS. No Stage 8 tracked source files are removed. The obsolete
`src/ai/.gitkeep` and `src/core/.gitkeep` should already be absent.
Do not remove the remaining placeholders: they preserve future directories.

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
   Auto-place fleet replaces all placements. Select Settings > Difficulty before Start Battle, which confirms the fleet and begins actual play. Click an untargeted
   enemy square on your turn. The computer responds automatically.
6. Select and run `battleships_regression_tests` to execute all engine tests.
   In the run configuration, optionally add `--suite stage09` to run only
   the Stage 9 AI suite (including the reproducible benchmarks).
7. Run `battleships_board_tests`, `battleships_deployment_tests` and
   `battleships_combat_tests`, or use CTest to run all eleven registered tests (GUI tests use the offscreen platform).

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

To build only the standard C++ core and AI libraries and their tests with CMake:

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
sources="src/core/ship.cpp src/core/board.cpp src/core/gameengine.cpp src/core/fleetdeployment.cpp tests/test_support.cpp tests/test_fixtures.cpp tests/regression_main.cpp tests/stage03_core_tests.cpp tests/stage04_rules_tests.cpp tests/stage05_exhaustive_tests.cpp tests/stage07_deployment_core_tests.cpp src/ai/randomstrategy.cpp src/ai/targetselection.cpp src/ai/hunttargetstrategy.cpp src/ai/placementstrategy.cpp src/ai/difficulty.cpp tests/stage08_combat_core_tests.cpp tests/stage09_ai_tests.cpp"
g++ -std=c++17 -O0 -g -Wall -Wextra -Wpedantic -I src/core -I src/ai $sources -o build-core-debug/battleships_regression_tests
./build-core-debug/battleships_regression_tests
g++ -std=c++17 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -I src/core -I src/ai $sources -o build-core-release/battleships_regression_tests
./build-core-release/battleships_regression_tests
```

Observed summary on the GCC 14.2.0 verification host for Debug and Release:

```text
Regression summary: 28 cases, 0 failed cases, 16381709 checks, 0 failures
```

To select just the new suite, list tests, or show command help:

```sh
./build-core-debug/battleships_regression_tests --suite stage09
./build-core-debug/battleships_regression_tests --list
./build-core-debug/battleships_regression_tests --help
ctest --test-dir build-core-debug -R '^stage09_ai$' --output-on-failure
```

See `tests/README.md` for the complete suite inventory.

## Stage 9 acceptance checks

| Coverage | Observed/required result |
|---|---|
| Difficulty selection | Medium preselected, all three choices exclusive, current level visible, disabled during battle, enabled again at New Game. |
| Easy | Exact Stage 8 uniform random targeting and prior regression retained. |
| Medium | Checkerboard hunt, adjacent follow-up, aligned extension, bridge, blocked-direction fallback and sunk-hit distinction. |
| Hard | Compatible independent placement counts verified against a candidate-centered oracle; sunk identities excluded and equal lengths counted separately. |
| Secrecy and legality | All policies receive only TargetingView and separate RNG; no repeat, out-of-bounds shots, illegal fallbacks, or hidden geometry access. |
| Comparison | 128 identical fleets per policy and 192 complete paired battles with exchanged starting sides. |
| GUI | Actual complete games using Easy, Medium and Hard; menu selection, battle lock, accepted history and final reveal. |

Run just the Stage 9 tests:

```sh
ctest --test-dir build-debug -R '^stage09_' --output-on-failure
./build-core-release/battleships_regression_tests --suite stage09
```

The combat GUI test executable supports `--suite stage08|stage09` and
an optional `--snapshot PATH` to capture the running window. On Linux use
QT_QPA_PLATFORM=offscreen for direct headless invocation.

See `docs/stage09-verification.md` for benchmark results, build evidence
and limitations. Native Windows and Ubuntu 24.04 desktop verification
remain pending; the native Debian Qt Debug and Release, plus isolated
core/AI Debug and Release builds, passed.

## Git workflow

After building, testing and approving the version in your existing repository:

```sh
git status
git add -A
git diff --cached --stat
git diff --cached --check
git commit -m "Stage 09: Add Easy Medium and Hard computer strategies"
```

Use double quotes in Windows Command Prompt. If the existing repository is
configured with origin/main, use your normal push procedure. No remote commit
or push is made by the supplied ZIP.

## Learning guides

- `docs/stage09-learning-guide.md`: difficulty policies, hunt/target scoring,
  placement enumeration, shared tie selection and balanced benchmarking.
- `docs/stage09-verification.md`: current verification report.
- `docs/stage08-learning-guide.md`: strategy interface, public observations,
  random target selection, turn orchestration, timer lifetime and combat testing.
- `docs/stage08-verification.md`: historical Stage 8 verification report.
- `docs/stage07-learning-guide.md`: transactional placement, previews, random
  backtracking, selection, controller state and confirmation.
- `docs/stage07-verification.md`: historical Stage 7 verification report.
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
