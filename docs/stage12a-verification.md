# Stage 12 maintenance update — version 0.12.1

20 December 2026. Baseline: supplied Battleships_Stage12_v0.12.0_Source(1).zip,
SHA-256 3dfb7b3755f720afd439dcd650ce738aab80c2ca7ae7d303560f6a13fa06ce59.

## Changes and design

The square grids use fixed 20-pixel label gutters rather than a full-cell
gutter. Less margin, one shared heading/portrait row, and a short,
scrollable shot log allocate more of the client area to the board.
Deployment controls remain available; no engine state or rule depends on
widget size. The main window and inspector/history use one screen-budget
helper that accounts for taskbars and reserves room for native frames.
The layout is responsive and can expand on larger screens.

The new four ship images preserve the original transparent canvas aspect
ratios, with larger distinctive silhouettes. The carrier, ocean, impact
textures and all ten sounds remain byte-identical. About text retains the
technical notes and adds Karen Büyükaşıkoğlu and (C) 2026 in both
languages. All former Turkish application-title references now say Amiral
Battı, including the save-file filter. Catalog IDs remain unchanged.

## Observed dimensions

Qt 6.8.2 offscreen; 96 DPI logical pixels, device pixel ratio 1.

| Display/client | Grid side, per board |
|---|---:|
| 640 x 480 virtual screen, 624 x 440 client | 250 px |
| 624 x 400 compact client | 210 px |
| 1100 x 740 client | 510 px |

A 640 x 480 display cannot hold two 510-pixel-wide grids side by side.
The compact design maximizes usable board area within the available
display. It scales up when additional space is available. The previous
Stage 12 preview at 1100 x 740 had two 320 x 320 grids.

The simulated VGA initial window frame measured 628 x 444 and was fully
contained in the 640 x 480 screen. Both languages, placement, all major
controls, battle log, actual shot input and About credits were exercised.
The heatmap, history, audiovisual settings and rules dialog frames fit
the same virtual screen. Actual desktop decorations, native file dialogs
and high-DPI/font scaling depend on the target operating system.

## Verification

Debian 13 x86-64, GCC 14.2.0, CMake 3.31.6 and Qt 6.8.2. Separate Debug
and Release builds used -Wall -Wextra -Wpedantic -Werror. All 18 registered
CTest entries pass in each configuration. The added layout regression
also passed on an actual simulated 640 x 480 Qt screen in both builds.
A screenshot run additionally verified image saving and compact battle
and deployment layout at the full VGA client size.

The isolated standard C++ source tree contained only core, AI, benchmark
and headless test sources (no GUI, preferences, assets or translations).
Debug and Release both pass 8/8 tests. The production engine, AI, session
and history code are byte-for-byte identical to the baseline. No source
files were removed. Previous obsolete resources/.gitkeep remains absent.

Native Windows installation and actual monitor/window-manager behavior
are not tested in this Linux container. The pre-existing Stage 12 audio
device verification limitation remains; no sounds or audio code changed.

For a Qt version whose offscreen platform supports a configuration file,
the strict VGA test can also be run manually on Linux:

```sh
QT_QPA_PLATFORM="offscreen:configfile=$PWD/tests/vga_offscreen.json" \
  ./build-debug/battleships_layout_tests --vga
```

Ordinary CTest uses the platform-independent compact-client test and
therefore does not require support for the custom offscreen screen JSON.
