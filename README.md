# Naval Battle (battleships)

Stage 4 — Game rules | Version 0.4.0

An original cross-platform desktop naval strategy game developed in C++17,
Qt 6 Widgets and CMake, with one human player versus the computer.

## Stage 4 scope

The existing C++17 coordinate, ship and placement validation is retained.
Board now records incoming shot marks and derives water, ship, miss, hit
and sunk states. GameEngine owns both boards, validates the deployment/battle
lifecycle, accepts only the current side's shot, alternates on valid
non-winning shots, records chronological observations and declares immediate
victory on the fifth opposing ship's sinking. Rejections consume no turn
and do not change the game. The separate TargetingView masks unfired water
and undiscovered enemy ships as Unknown and reveals only confirmed sunk
geometry, so a future AI can operate without hidden information.

The GUI is still the Stage 2 window with updated stage labels and Rules help.
New Game remains disabled because interactive fleet deployment, graphical
boards and the computer strategy are later stages. The whole synchronous
game engine is playable by test software, without Qt or a human interface.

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
  stage03_core_tests.cpp
  stage04_rules_tests.cpp
  README.md
benchmarks/
docs/
```

Empty planned directories contain .gitkeep so Git preserves them.
The earlier obsolete `src/core/.gitkeep` remains absent.
The existing Stage 1 SRS is unchanged and remains the governing specification.

## Updating an existing project

The Stage 4 source ZIP is cumulative and includes the existing Stage 3 model
and Stage 2 application. Extract it into your existing project directory (e.g.
`C:\QtProjects\battleships`), keeping your .git directory, .gitattributes
and SRS. Stage 4 removes no additional files; the obsolete `src/core/.gitkeep`
should already have been removed in Stage 3. Do not remove the other
placeholders: they preserve future directories.

## Windows — Qt Creator (recommended)

1. Open the root `CMakeLists.txt` using File > Open File or Project.
2. Select a Desktop Qt 6 kit matching its installed MinGW or MSVC compiler.
3. Configure an out-of-source build directory (the default
   BATTLESHIPS_BUILD_GUI=ON and BUILD_TESTING=ON build the GUI and both test executables).
4. Choose the Debug or Release build configuration and press Ctrl+B.
5. Select the `battleships` runnable target and press Ctrl+R to see the window.
6. Select and run `battleships_core_tests` (Stage 3 regression) and
   `battleships_rules_tests` (Stage 4 engine tests) separately.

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

For a Linux host with GCC but no CMake, compile the exact same sources directly
with the commands below. Both executables are independent of Qt:

```sh
mkdir -p build-core
g++ -std=c++17 -O0 -g -Wall -Wextra -Wpedantic -I src/core src/core/ship.cpp src/core/board.cpp src/core/gameengine.cpp tests/stage03_core_tests.cpp -o build-core/battleships_core_tests
./build-core/battleships_core_tests
g++ -std=c++17 -O0 -g -Wall -Wextra -Wpedantic -I src/core src/core/ship.cpp src/core/board.cpp src/core/gameengine.cpp tests/stage04_rules_tests.cpp -o build-core/battleships_rules_tests
./build-core/battleships_rules_tests
```

Observed output on the GCC 14.2.0 verification host:

```text
Stage 3 core: 94867 checks, 0 failures
Fixture simulations: 64 games, 37 human wins, 27 computer wins
Stage 4 rules: 113072 checks, 0 failures
```

The Stage 4 count and simulated win distribution may differ with the
standard library's std::shuffle implementation. All assertions must pass;
these test simulations are not AI performance benchmarks.

## Stage 4 acceptance checks

| Check | Expected result |
|---|---|
| Stage 3 regression | All existing dimensions, geometry, placement and inspection tests pass. |
| Start and placement | Both valid fleets required; human first; deployment forbidden during/after battle. |
| Combat | Shot on water = Miss; shot on intact ship = Hit or Sunk on final segment. |
| Repeated/invalid/out-of-turn shot | No mutation, no accepted history record, no turn consumption. |
| Sunk ship | All its own hit squares become Sunk; identity, length, coordinates known; neighboring ships/water unaffected. |
| Turn progression | Every accepted non-winning shot passes turn, including hit and sunk. |
| Victory | Fifth ship's sinking immediately ends the battle; no retaliation; either side can win. |
| Hidden information | Unknown hides unfired water/ships; normal hits conceal ship identity; only sunk geometry revealed. |
| History/reset | Accepted moves recorded in order; explicit reset clears both fleets, marks, history, winner and turn. |
| Post-game reveal | Full board view is available for display only after Finished. |
| GUI regression | stage02_smoke passes; Rules/About and Exit remain operational, New Game disabled. |

Full cross-platform acceptance requires actual Qt development environments
on Windows and Ubuntu, plus CMake/CTest verification. Refer to
`docs/stage04-verification.md` for executed tests and outstanding checks.

## Git workflow

After building, testing and approving the version in your existing repository:

```sh
git status
git add -A
git diff --cached --stat
git diff --cached --check
git commit -m "Stage 04: Implement headless combat rules and game engine"
```

Use double quotes in Windows Command Prompt. If the existing repository is
configured with origin/main, use your normal push procedure. No remote commit
or push is made by the supplied ZIP.

## Learning guides

- `docs/stage04-learning-guide.md`: combat, state transitions, shot marks,
  history, protected targeting view and a complete headless example.
- `docs/stage04-verification.md`: current verification report.
- `docs/stage03-learning-guide.md`: model, classes, encapsulation, enum classes,
  std::array, std::optional, coordinate validation and examples.
- `docs/stage02-learning-guide.md`: historical GUI/CMake introduction.
- `docs/stage03-verification.md`: historical Stage 3 verification report.
- `docs/stage02-verification.md`: historical Stage 2 report.
