# Naval Battle (battleships)

Stage 2 — Project skeleton | Version 0.2.0

An original cross-platform desktop naval strategy game developed in C++17,
Qt 6 Widgets and CMake, with one human player versus the computer.

## Stage 2 scope

This version starts an empty application window with Game and Help menus.
Game > Exit, Help > Rules and Help > About Naval Battle work. New Game is
deliberately disabled: the game engine and deployment system belong to
later stages. No fleet or board is displayed yet.

Proposed minimum versions: Qt 6.2, CMake 3.16 and a C++17 compiler.
The exact toolchain versions actually verified are recorded separately
in `docs/stage02-verification.md`. Windows and Linux use the same sources.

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
  core/         # Stage 3: domain types and rules
  ai/           # Stage 8 onward: computer strategies
  persistence/  # Stage 12: save/resume
resources/
tests/
benchmarks/
docs/
```

Empty planned directories contain a .gitkeep placeholder so Git preserves
them. The Stage 1 SRS already in your repository remains unchanged and
is the governing specification.

## Windows — Qt Creator (recommended)

1. Extract the Stage 2 ZIP into your existing project directory (e.g.
   `C:\QtProjects\battleships`). Preserve its existing .git directory,
   .gitattributes and Stage 1 specification.
2. Start Qt Creator, choose File > Open File or Project and select the
   root `CMakeLists.txt`.
3. Configure a Desktop Qt 6 kit with the installed matching MinGW or MSVC
   compiler, and select an out-of-source build directory.
4. Choose Build (Ctrl+B) and then Run (Ctrl+R).
5. Confirm that the window, menus, rules, About and Exit behave as
   described in the manual checks below.

The Qt Creator kit supplies the appropriate CMake installation, Qt
location and compiler environment. Do not mix Qt libraries built for
different compiler toolchains.

Optional command-line build: use a command prompt configured for your
Qt kit, then run the following, replacing the example Qt path with the
actual installed kit and ensuring Ninja is available:

```bat
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\mingw_64" -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
build\battleships.exe
```

For a Visual Studio generator, do not use the MinGW Qt path. Select the
matching MSVC kit, use `cmake --build build --config Debug`,
`ctest --test-dir build -C Debug --output-on-failure`, and run the
executable from the selected configuration subdirectory. Qt runtime
DLLs must be available via the kit environment.

## Ubuntu Linux — command line

Install development prerequisites if they are not already installed:

```sh
sudo apt update
sudo apt install build-essential cmake qt6-base-dev
```

From the project root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/battleships
```

Launch the GUI in a graphical desktop session. The CTest smoke test
does not require a display because it sets QT_QPA_PLATFORM=offscreen.

On Ubuntu, Qt Creator may also be used with a correctly configured
Desktop Qt 6 kit. If you use a separately installed Qt SDK, set
CMAKE_PREFIX_PATH to the installation for the selected compiler when
configuring CMake.

## Manual Stage 2 acceptance checks

| Check | Expected result |
|---|---|
| Configure and build | No missing source files or compilation errors. |
| Launch | A resizable window titled Naval Battle appears. |
| Game > New Game | Disabled until game setup is implemented. |
| Help > Rules | Displays the agreed rules and fleet lengths. |
| Help > About Naval Battle | Displays version 0.2.0 and Stage 2. |
| Game > Exit | Closes the application normally. |
| Title-bar close | Closes the application normally. |
| CTest smoke test | stage02_smoke passes; return code 0. |

## Git workflow

If the folder is already a Git repository, do NOT initialise another
repository, delete .git or replace your remote. Copy the Stage 2 files
into that existing repository and inspect the changes.

For a genuinely new, unversioned folder only:

```sh
git init -b main
```

After compiling, testing and approving the stage:

```sh
git status
git add -A
git diff --cached --stat
git diff --cached --check
git commit -m "Stage 02: Create Qt 6 project skeleton"
```

The double quotes also work in Windows Command Prompt. If the existing
repository is configured with origin/main, use your normal push procedure.
No remote commit or push is made by the supplied ZIP.

## Learning guide

See `docs/stage02-learning-guide.md` for an explanation of CMake,
QApplication, the event loop, MainWindow, layouts, menus, signals,
slots, ownership and testing.
