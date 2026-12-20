# Stage 10 verification — v0.10.0 (20 December 2026)

## Baseline and scope

- Input archive: Battleships_Stage09_v0.9.0_Source(1).zip.
- SHA-256: be0b76d63feb7e2f3f92021723e216dd9822691b9c89146680a37b82770d41cd
- All ten production src/core files, both BoardWidget production files,
  ComputerStrategy interface, Easy and Medium policies, shared legal
  selector and difficulty factory remain byte-for-byte identical.
- Existing Hard placement enumeration is preserved. It now records
  independent compatible/hit-supporting placement totals per ship identity
  and shares the active score map function with the new inspector.
- Added Qt HeatmapDialog and controller integration. Only public targeting
  views and the actual accepted coordinate enter the dialog. Current and
  pre-shot decisions remain separate snapshots. No RNG is consumed in
  visualization, and no shot submission path is added.
- No tracked source files removed.

## Build verification

Native Debian GNU/Linux 13 x86-64, GCC 14.2.0, CMake 3.31.6, Qt 6.8.2.
Separate native Debug and Release builds configured and compiled with
-Wall -Wextra -Wpedantic -Werror. Qt/CMake were installed in the existing
verification sysroot. Qt discovery reported optional XKB development
metadata missing, but the native builds and offscreen tests succeeded.

| CTest entry | Debug | Release |
|---|---|---|
| stage03_core | PASS | PASS |
| stage04_rules | PASS | PASS |
| stage05_exhaustive | PASS | PASS |
| stage07_deployment_core | PASS | PASS |
| stage08_combat_core | PASS | PASS |
| stage09_ai | PASS | PASS |
| stage10_probability | PASS | PASS |
| stage06_boards | PASS | PASS |
| stage07_deployment_gui | PASS | PASS |
| stage08_combat_gui | PASS | PASS |
| stage09_difficulty_gui | PASS | PASS |
| stage10_heatmap_gui | PASS | PASS |
| stage02_smoke | PASS | PASS |
| Total | 13/13 | 13/13 |

After clarifying the hit-supporting placement summary label and improving
cell-text contrast, rebuilt Debug and reran all six GUI CTest entries
successfully; rebuilt Release and reran all 13 CTest entries successfully.
A later comment-only placement correction has no effect on compilation.

## Independent source graph

An isolated copy contained CMakeLists.txt, src/core, src/ai and only the
seven headless test suites plus common fixtures and harness. It contained
no src/gui, src/main.cpp, GUI tests or GUI resources. Both independent
BATTLESHIPS_BUILD_GUI=OFF builds passed 7/7 CTest entries in Debug and Release.
ldd on the isolated Release regression executable shows standard C++ and
system libraries only (no Qt). Native test and application executables
have executable permissions; no compiled binaries are included in the ZIP.

## Regression counts

| Component | Cases | Checks |
|---|---:|---:|
| Retained headless Stage 3–9 | 28 | 16,381,709 |
| Stage 10 probability model | 3 | 535,021 |
| Stage 6 board GUI | 4 | 2,959 |
| Stage 7 deployment GUI | 3 | 1,501 |
| Stage 8 combat GUI | 3 | 49,681 |
| Stage 9 difficulty GUI | 3 | 43,760 |
| Stage 10 heatmap GUI | 2 | 37,090 |
| Total, excluding separate application smoke | 46 | 17,051,721 |

Zero failures in both configurations on the verification host. Stage 9
seeded benchmark targeting results and all earlier check counts remain
unchanged. The optional screenshot run adds two assertions and passed.

## New correctness evidence

- Empty-board compatible placement totals (by identity): 120, 140, 160,
  160, 180 = 760; A1 coverage 10, E5 coverage 34, summed coverage 2,480.
- Corner miss removes 10 placements; corner hit creates 10 hit-supported
  placements (two per identity) and adjacent scores of 5.
- Independent run-length oracle counts compatible windows by subtracting
  all-Hit windows from Unknown-or-Hit windows; counts hit-supporting by
  removing all-Unknown windows. This differs from the production algorithm
  that enumerates individual origins and directions.
- All 1,458 horizontal/vertical six-cell ternary patterns verified.
- Real public observations checked through 32 fully completed seeded games.
- Tested cells have zero score and cannot be selected. Actual strategy
  selects a maximum active score, with the existing random tie-breaking
  and legal fallback for exhausted heuristic scores. All earlier Stage 9
  independent per-cell placement-score tests were retained and passed.
- GUI tests verify both snapshots and all three maps through a seeded
  Hard match; actual accepted computer moves match the reference sequence
  even when the inspector is repeatedly toggled, closed and reopened.
- Inspector unavailable during deployment and non-Hard battles; reset
  clears both snapshots and disables the menu item.
- The real screenshot was captured from the pre-shot view of a Hard
  decision. It shows 692 total compatible placements, 32 intersecting
  unresolved hits, D7 as an existing hit, and D6 and E7 with tied maximum
  active scores of 12. D6 is the actual accepted selected target.

## Limitations and design decisions

Native target Windows MinGW/MSVC and Ubuntu 24.04 desktop builds have
not been executed. Qt 6.2+ / C++17 remain the proposed targets. Native
themes, physical input and DPI need verification on the intended machines.
Offscreen plugin informational warnings about raise/propagateSizeHints
are expected and did not prevent the GUI checks. No new sanitizer campaign
was performed.

The Hard algorithm still counts individual vessel placements independently;
it does not compute exact joint fleet probabilities or guarantee optimal
play. The colour scale is relative to the displayed map's maximum.
Current observations are not a prediction of the random tie-break. The
optional modeless inspector is deliberately Hard-only rather than an
additional human-targeting assistant for other levels.

## Reproduce and update

Choose Settings > Difficulty > Hard, deploy and start the battle, then
Settings > Computer targeting heatmap. Use the two snapshot options and
three map options for analysis. To run only Stage 10:

```sh
ctest --test-dir build-debug -R '^stage10_' --output-on-failure
```

Extract the cumulative Stage 10 archive over the previous tree, preserving
the existing .git directory and original SRS. Reconfigure build directories.
No newly obsolete source files require deletion. No Git remote operations
were made.
