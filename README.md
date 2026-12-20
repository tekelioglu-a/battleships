# Naval Battle (battleships)

Stage 3 — Board and ship representation | Version 0.3.0

An original cross-platform desktop naval strategy game developed in C++17,
Qt 6 Widgets and CMake, with one human player versus the computer.

## Stage 3 scope

The new `battleships_core` library implements Coordinate, ShipType, Orientation,
CellState, Ship and Board. It validates coordinates, ship placement, bounds,
overlap and unique fleet identities; inspects both individual cells and complete
10 × 10 occupancy snapshots; and tracks deployed ships and occupied squares.
A fixed-size fleet array is the single source of placement state.

The GUI is still the Stage 2 window, with updated version/stage labels. Its
Rules dialogue obtains numerical board and fleet values from the shared core.
Game > Exit, Help > Rules and Help > About Naval Battle remain functional
in design. New Game remains disabled because combat, interactive deployment
and graphical boards are not part of this stage. No game or AI can be played yet.

The proposed minimum versions remain Qt 6.2, CMake 3.16 and a C++17 compiler.
The independent core tests require no Qt.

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
  ai/           # Stage 8 onward: computer strategies
  persistence/  # Stage 12: save/resume
resources/
tests/
  stage03_core_tests.cpp
  README.md
benchmarks/
docs/
```

Empty planned directories contain .gitkeep so Git preserves them.
The previous `src/core/.gitkeep` is now redundant and is not in the new package.
The existing Stage 1 SRS is unchanged and remains the governing specification.

## Updating an existing project

The Stage 3 source ZIP is cumulative and includes the existing Stage 2
application. Extract it into your existing project directory (e.g.
`C:\QtProjects\battleships`), keeping your .git directory, .gitattributes
and SRS. Because extracting files cannot delete old files, remove the previous
`src/core/.gitkeep` if present; use `git rm src/core/.gitkeep` if tracked.
Do not delete the other placeholders: they preserve future directories.

## Windows — Qt Creator (recommended)

1. Open the root `CMakeLists.txt` using File > Open File or Project.
2. Select a Desktop Qt 6 kit matching its installed MinGW or MSVC compiler.
3. Configure an out-of-source build directory (the default
   BATTLESHIPS_BUILD_GUI=ON and BUILD_TESTING=ON build both targets).
4. Choose the Debug or Release build configuration and press Ctrl+B.
5. Select the `battleships` runnable target and press Ctrl+R to see the window.
6. Select and run the `battleships_core_tests` target to exercise Stage 3.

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

For a Linux host with GCC but no CMake, compile the exact same sources directly:

```sh
mkdir -p build-core
g++ -std=c++17 -O0 -g -Wall -Wextra -Wpedantic -I src/core src/core/ship.cpp src/core/board.cpp tests/stage03_core_tests.cpp -o build-core/battleships_core_tests
./build-core/battleships_core_tests
```

Expected output for the supplied test suite:

```text
Stage 3 core: 94867 checks, 0 failures
```

## Stage 3 acceptance checks

| Check | Expected result |
|---|---|
| Coordinate validation | A1 = {0,0}; J10 = {9,9}; outside indices rejected. |
| Ship metadata | Aircraft carrier 5, battleship 4, cruiser 3, submarine 3, destroyer 2. |
| Geometry | Valid horizontal/vertical contiguous placement; out-of-board placement rejected. |
| Placement | Both preview and placement agree; failed placements do not mutate the board. |
| Duplicate and overlap | Reject repeated type or intersecting squares; touching ships allowed. |
| Complete fleet | Five distinct ship types, 17 occupied cells and 83 water cells. |
| Inspection | Valid coordinates distinguish water/ship; invalid queries return nullopt. |
| Core tests | stage03_core passes in Debug and Release. |
| GUI regression | stage02_smoke passes; Rules/About and Exit remain operational, New Game disabled. |

The last GUI checks require an actual Qt development installation. Refer to
`docs/stage03-verification.md` for executed tests and pending verification.

## Git workflow

After building, testing and approving the version in your existing repository:

```sh
git status
git add -A
git diff --cached --stat
git diff --cached --check
git commit -m "Stage 03: Implement board and ship representation"
```

Use double quotes in Windows Command Prompt. If the existing repository is
configured with origin/main, use your normal push procedure. No remote commit
or push is made by the supplied ZIP.

## Learning guides

- `docs/stage03-learning-guide.md`: model, classes, encapsulation, enum classes,
  std::array, std::optional, coordinate validation and examples.
- `docs/stage02-learning-guide.md`: historical GUI/CMake introduction.
- `docs/stage03-verification.md`: the current verification report.
- `docs/stage02-verification.md`: historical Stage 2 report.
