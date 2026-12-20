# Naval Battle (battleships)

Stage 13 — Version 0.13.0

An original cross-platform desktop naval strategy game developed in C++17,
Qt 6 Widgets, Qt Multimedia and CMake, with one human player versus the computer.

## Stage 13 — Distribution (0.13.0)

The GUI application can now be packaged for installation without a Qt SDK.
See [distribution instructions](docs/STAGE13_DISTRIBUTION.md) for the native
Windows MSI/EXE and Ubuntu 24.04 DEB build, test and installation procedures.
The source-only headless build is unchanged.

## Stage 12 maintenance update (0.12.1)

The Turkish application title is now **Amiral Battı**. Help > About
identifies the developer as **Karen Büyükaşıkoğlu**, (C) 2026, in either
language. The English application name remains Naval Battle.

The initial window is sized to the usable screen and leaves space for the
native frame. Both boards remain the same square 10 × 10 game boards; only
the presentation is changed. At a simulated 640 × 480 VGA screen the
624 × 440 client contains two 250 × 250 grids. A 624 × 400 client (with
additional taskbar allowance) contains two 210 × 210 grids. At 1100 × 740
the measured grid size is 510 × 510, compared with 320 × 320 in the
previous Stage 12 preview. Actual pixels depend on font/DPI scaling and
native window decorations. On larger screens the user can resize or maximize.

The four smaller ship images have wider hulls and bolder silhouettes,
turrets, decks and superstructures. The original carrier, ocean, effects
and audio resources are retained unchanged. The fleet portraits sit beside
the headings, and the chronological log still scrolls through the complete
history. The optional heatmap and history information dialogs are sized
to the screen with scrollbars where needed.

See `docs/stage12a-verification.md` for the bilingual compact-layout and
credits tests, and the independent Linux Debug/Release and headless results.

## Stage 12 scope

The existing two-board layout now contains original overhead ship artwork,
textured ocean boards, a miniature fleet roster beside each heading, a
high-contrast active-board border and gold last-shot brackets. Permanent
miss, hit and sunk markers remain recognizable without colour or animation.
Enemy portraits represent known fleet identities, not undiscovered positions.

Optional nonblocking animations show placement, targeting pulses, water
splashes, explosions, smoke and the final result. Original synthesized WAV
cues convey placement, invalid actions, cannon fire, miss, hit, sinking, turn
readiness, victory and defeat. The optional low-volume ocean loop is off by
default. No assets are downloaded at runtime.

Open **Settings > Audio and visual preferences…** (Turkish: **Ayarlar > Ses
ve görüntü tercihleri…**) to control sound, master volume, ambient sound
and animation independently. Settings are stored in the same existing INI
file as difficulty and language. Defaults: sound enabled, volume 70%, ambient
off, animations enabled. Disabling animation preserves all permanent markers.
An unavailable audio output is harmless: combat and visual feedback continue.
A loading cue may be skipped; no shot or AI turn waits for playback.

The engine, AI algorithms, random streams, save-game format and history
remain unchanged. View state is reconstructed from accepted game history;
resuming does not replay old sounds or animation. The headless build remains
entirely Qt-free. The desktop build now requires the Qt Multimedia module.

Stage 12 documentation: `docs/stage12-learning-guide.md`,
`docs/stage12-verification.md`, and `resources/README.md`.

## Stage 11 scope (retained)

Stage 11 combines the proposed AI benchmarking and game-management stages.
The Easy, Medium and Hard algorithms are unchanged; the existing Settings >
Difficulty menu now remembers the last explicit selection on future launches.
Difficulty is locked during battle. English/Turkish localisation remains.

The **Game** menu now contains:

- **New Game**: discard the current board and deploy a fresh fleet.
- **Restart Battle**: begin again with exactly the same two complete fleets,
  no damage, a new attempt identity and the human firing first.
- **Save Game…** (Ctrl+S): save a named JSON file, including partial deployment,
  accepted shots, active difficulty and both random generator states.
- **Resume Game…** (Ctrl+O): validate the selected checkpoint and restore the
  board, battle history, current turn and Hard AI inspection data.
- **History and Statistics…**: view completed games, wins, losses, win rate
  and mean human shots in victories, per difficulty.

The session and history files are versioned JSON. QSaveFile performs atomic
replacement; replay through the authoritative engine rejects illegal state.
The GUI pauses the computer timer during management dialogs. A valid resumed
computer turn schedules one response. Invalid input leaves the current
game unchanged. Saving is explicit, not automatic; keep saved files private
because they contain both original fleets. Restart uses the existing random
stream, not the original seed. History records the first completion of a
unique attempt ID; reopening a completed save does not duplicate it. An
abandoned match is not counted.

Run the new standard C++ benchmark executable in Release mode (no Qt or GUI
needed):

```sh
./build-release/battleships_ai_benchmark --pairs 1000 --solo 1000 --seed 11000 > results.csv
```

On Windows, use the corresponding built battleships_ai_benchmark.exe path.
This runs 6,000 full games (three distinct matchups, 1,000 side-swapped seed
pairs each), plus 3,000 identical-target-fleet trials. Measured results are
in `benchmarks/stage11_results.csv` and `docs/stage11-benchmark-report.md`.
The report describes statistical assumptions and timing limitations.
Machine learning is intentionally deferred until the conventional methods
have been evaluated.

## Stage 10a scope (retained)

Choose **Settings > Language > English / Türkçe** (Turkish: **Ayarlar >
Dil**). English is the default on first run. The selected language applies
immediately, even during combat or while the modeless heatmap is open.
Deployment geometry, difficulty, turn, pending computer action and score
selection are preserved. Existing battle-log entries are reformatted from
the engine's shot history rather than translated from rendered text.

The two UTF-8 Qt TS 2.1 XML files in `translations/` contain the same 175
stable, semantic message IDs. English is the authoritative source text.
The small `src/gui/localization.*` module reads these bundled XML files via
Qt Core's QXmlStreamReader, validates matching IDs and placeholders, and
provides a lookup function. The catalogs are compiled into the Qt resources
via AUTORCC; no LinguistTools component or external files are required.
Edit both catalogs and rebuild to change or add a message. Language choice
is stored through QSettings in the user's INI-format settings.

Application-owned text is translated; OS- or Qt-generated context menu
text is outside these two catalogs. No game engine or AI algorithm was
changed. See `docs/stage10a-learning-guide.md` for the architecture.

## Stage 10 scope (retained)

The Stage 9 Hard strategy already enumerated compatible placements of
surviving ship identities. Stage 10 makes its exact score model inspectable,
adds per-identity placement totals, shares the active-map selection between
the actual strategy and the presentation, and independently verifies the
combinatorial results. Easy and Medium behaviour and Hard target priority
are unchanged.

Choose **Settings > Difficulty > Hard**, deploy your fleet and select
Start Battle. Then open **Settings > Computer targeting heatmap**. The
modeless inspector evaluates only the computer's public observations of
your fleet. Switch between:

- Current observations, updated after accepted shots.
- Last computer decision, preserving the public observation before its
  actual shot and marking the selected square with an asterisk.

The score selector shows the active targeting map, all compatible placements,
or only the placements intersecting unresolved hits. Cell labels display
integer counts; colour intensity indicates relative score using the current
map's maximum. Miss, hit and sunk cells receive distinct symbols. The upper
summary reports independently counted compatible and hit-supporting
placements. The current mode and selected historical coordinate are explicit.

For a fresh 10 x 10 board, there are 760 independent compatible placements
across five identities, the corner score is 10, and a central square's
score is 34. A compatible placement contributes one count to each Unknown
square it covers. Known Miss and Sunk squares invalidate a hypothetical ship;
a wholly hit hypothesized unsunk vessel is also impossible. A compatible
hit-supporting placement takes precedence when one exists. When scores tie,
the existing uniform random selector chooses among the maximum-scoring
unshot cells; zero-score fallback stays legal.

These are placement counts, not exact posterior probabilities. Ships may
touch, so neighbours of sunk cells are not automatically excluded. The
inspector does not access hidden boards, consume RNG, propose shots or
change the battle. It may remain open after a Hard game for review and is
cleared and closed on New Game or window closure. All production core
files, game board rendering, turn rules and other difficulty policies remain
unchanged.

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
    heatmapdialog.h / .cpp
    localization.h / .cpp
    historydialog.h / .cpp
    visualassets.h / .cpp
    visualeffects.h / .cpp
    fleetstrip.h / .cpp
    soundmanager.h / .cpp
    audiovisualdialog.h / .cpp
  persistence/
    preferences.h / .cpp
    jsonfile.h / .cpp
    sessionstore.h / .cpp
    history.h / .cpp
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
resources/
  audiovisual.qrc
  graphics/
  sounds/
  README.md
tools/
  generate_audiovisual_assets.py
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
  stage10_probability_tests.cpp
  stage10_heatmap_gui_tests.cpp
  stage10a_i18n_gui_tests.cpp
  stage11_management_tests.cpp
  stage12_audiovisual_tests.cpp
  README.md
translations/
  battleships_en.ts
  battleships_tr.ts
  battleships_translations.qrc
benchmarks/
  ai_benchmark.cpp
  stage11_results.csv
docs/
```

Empty planned directories contain .gitkeep so Git preserves them.
The earlier obsolete `src/core/.gitkeep` remains absent.
The existing Stage 1 SRS is unchanged and remains the governing specification.

## Updating an existing project

The Stage 12 source ZIP is cumulative and includes the existing game engine
and Stage 2 application. Extract it into your existing project directory (e.g.
`C:\QtProjects\battleships`), keeping your .git directory, .gitattributes
and SRS. The newly redundant resources/.gitkeep placeholder has been removed; delete it in the existing working tree if present. The former benchmarks/.gitkeep should also be absent. The obsolete
`src/ai/.gitkeep` and `src/core/.gitkeep` should already be absent.
Do not remove unrelated user-maintained files.

Reconfigure CMake after updating. The old standalone test targets
`battleships_core_tests` and `battleships_rules_tests` have been replaced by
the unified runner; stale copies in old build directories may be removed.
The CTest names `stage03_core` and `stage04_rules` remain available.

## Windows — Qt Creator (recommended)

1. Open the root `CMakeLists.txt` using File > Open File or Project.
2. Select a Desktop Qt 6 kit matching its installed MinGW or MSVC compiler. Install **Qt Multimedia** for that exact kit using the Qt Maintenance Tool if it is not already installed.
3. Configure an out-of-source build directory (the default
   BATTLESHIPS_BUILD_GUI=ON and BUILD_TESTING=ON build the GUI, engine regression and graphical regression executables).
4. Choose the Debug or Release build configuration and press Ctrl+B.
5. Select the `battleships` runnable target and press Ctrl+R to deploy your fleet.
   Select a ship, hover to preview, rotate using the button or R, and click the
   intended first square. To move a ship, select its Placed entry and choose
   a new valid position. Remove ship returns it to the undeployed fleet.
   Auto-place fleet replaces all placements. Select Settings > Difficulty before Start Battle, which confirms the fleet and begins actual play. Click an untargeted
   enemy square on your turn. The computer responds automatically. In Hard mode,
   open Settings > Computer targeting heatmap to inspect the live AI scores.
6. Select and run `battleships_regression_tests` to execute all engine tests.
   In the run configuration, optionally add `--suite stage10` to run only
   the Stage 10 placement-count regression.
7. Run `battleships_board_tests`, `battleships_deployment_tests` and
   `battleships_combat_tests`, `battleships_heatmap_tests`,
   `battleships_i18n_tests`, `battleships_management_tests`, and `battleships_audiovisual_tests`, and `battleships_layout_tests`, or use CTest to run all eighteen registered tests (GUI tests use the offscreen platform).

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
sudo apt install build-essential cmake qt6-base-dev qt6-multimedia-dev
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
sources="src/core/ship.cpp src/core/board.cpp src/core/gameengine.cpp src/core/fleetdeployment.cpp tests/test_support.cpp tests/test_fixtures.cpp tests/regression_main.cpp tests/stage03_core_tests.cpp tests/stage04_rules_tests.cpp tests/stage05_exhaustive_tests.cpp tests/stage07_deployment_core_tests.cpp src/ai/randomstrategy.cpp src/ai/targetselection.cpp src/ai/hunttargetstrategy.cpp src/ai/placementstrategy.cpp src/ai/difficulty.cpp tests/stage08_combat_core_tests.cpp tests/stage09_ai_tests.cpp tests/stage10_probability_tests.cpp"
g++ -std=c++17 -O0 -g -Wall -Wextra -Wpedantic -I src/core -I src/ai $sources -o build-core-debug/battleships_regression_tests
./build-core-debug/battleships_regression_tests
g++ -std=c++17 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -I src/core -I src/ai $sources -o build-core-release/battleships_regression_tests
./build-core-release/battleships_regression_tests
```

Observed summary on the GCC 14.2.0 verification host for Debug and Release:

```text
Regression summary: 31 cases, 0 failed cases, 16916730 checks, 0 failures
```

To select just the new suite, list tests, or show command help:

```sh
./build-core-debug/battleships_regression_tests --suite stage10
./build-core-debug/battleships_regression_tests --list
./build-core-debug/battleships_regression_tests --help
ctest --test-dir build-core-debug -R '^stage10_probability$' --output-on-failure
```

See `tests/README.md` for the complete suite inventory.

## Stage 10 acceptance checks

| Coverage | Observed/required result |
|---|---|
| Analytic counts | Empty board: 760 placements, corner 10, central 34; sum of all coverage 2,480; corner miss removes 10 placements. |
| Independent run oracle | 1,458 exhaustive six-cell patterns (all 3^6 patterns on both axes) and seeded real battle snapshots. |
| Active score | Actual Hard target is an Unknown maximum of the same active grid; randomized ties and zero-score fallback unchanged. |
| GUI heatmap | Actual current and pre-shot scores, all three map selectors, tested markers, exact chosen target, numerical labels and relative colour scale. |
| Lifecycle | Modeless, Hard-only, no stale snapshot on reset, close/reopen while playing, no extra RNG consumption or outgoing shots. |
| Regression | All preceding suites retained; 18 registered CTest tests including the Stage 12 maintenance update. |

Run just the Stage 10 tests:

```sh
ctest --test-dir build-debug -R '^stage10_' --output-on-failure
./build-core-release/battleships_regression_tests --suite stage10
```

The heatmap GUI test supports an optional `--snapshot PATH` argument to
capture a real pre-shot decision. On Linux use QT_QPA_PLATFORM=offscreen
for direct headless invocation. The original Stage 8/9 GUI executable and
Stage 9 benchmark remain available.

See `docs/stage12-verification.md` for the latest build evidence and limitations.
Run only the Stage 11 tests with `ctest --test-dir build-debug -R "^stage11_" --output-on-failure`.
Run only the bilingual tests with `ctest --test-dir build-debug -R "^stage10a_" --output-on-failure`.
Native Windows and Ubuntu 24.04 desktop verification remain pending. Physical audio output could not be auditioned in the verification environment.

## Git workflow

After building, testing and approving the version in your existing repository:

```sh
git status
git add -A
git diff --cached --stat
git diff --cached --check
git commit -m "Stage 12: Improve VGA layout, ship artwork and credits"
```

Use double quotes in Windows Command Prompt. If the existing repository is
configured with origin/main, use your normal push procedure. No remote commit
or push is made by the supplied ZIP.

## Learning guides

- `docs/stage12-learning-guide.md`: resources, painting, Qt animation, audio and preferences.
- `docs/stage12-verification.md`: latest build and test report.

- `docs/stage11-learning-guide.md`: balanced trials, timing, atomic storage, replay and history.
- `docs/stage11-benchmark-report.md`: results and interpretation.
- `docs/stage11-verification.md`: retained Stage 11 build and test report.

- `docs/stage10a-learning-guide.md`: ID-based XML catalogs, live retranslation and saved preferences.
- `docs/stage10a-verification.md`: Stage 10a verification report.

- `docs/stage10-learning-guide.md`: combinatorial placement counts, active
  score maps, live and historical heatmap, independent run-count oracle.
- `docs/stage10-verification.md`: Stage 10 verification report.
- `docs/stage09-learning-guide.md`: difficulty policies, hunt/target scoring,
  placement enumeration, shared tie selection and balanced benchmarking.
- `docs/stage09-verification.md`: historical Stage 9 verification report.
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
