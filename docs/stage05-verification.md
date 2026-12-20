# Stage 5 — Verification record

Version 0.5.0 | 20 December 2026

## Baseline and scope

Authoritative baseline: Battleships_Stage04_v0.4.0_Source(1).zip

SHA-256:
98385e5d7c6c51b5e089d023c5cfc89e28c52cc75faeaee2fa0e6db67ecd8b03

All eight src/core source/header files and src/main.cpp are unchanged from
the baseline. The only application-source change is the stage text in
src/gui/mainwindow.cpp. The project remains C++17, Qt 6 Widgets and CMake;
the new tests are standard C++17.

## Executed builds

Host: Debian GNU/Linux 13, x86-64, GCC 14.2.0.
The core and tests were copied into a separate tree with no GUI directory,
no desktop entry point and no Qt SDK. Built and executed independently as
Debug and Release in separate directories, plus a separate sanitizer build.
All three builds used these warning options with no diagnostics:

```text
-std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror
```

Configuration-specific options:

| Configuration | Options | Result | Observed run time |
|---|---|---|---:|
| Debug | -O0 -g -D_GLIBCXX_ASSERTIONS | PASS | 20.362 s |
| Release | -O3 -DNDEBUG | PASS | 0.384 s |
| ASan + UBSan | -O1 -g -D_GLIBCXX_ASSERTIONS -fsanitize=address,undefined -fno-omit-frame-pointer | PASS | 21.603 s |

Run times are host-specific measurements, not performance guarantees.
Sanitizers ran with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and
UBSAN_OPTIONS=halt_on_error=1. Leak detection was disabled because this
environment does not support LeakSanitizer reliably; no memory-leak
verification is claimed. No ASan or UBSan diagnostics occurred.
All executables had their executable permission set; ldd confirmed no Qt
dependency for the Release executable. The delivered archive is source only.

## Results

Each configuration produced the same test results:

| Case | Checks | Failures |
|---|---:|---:|
| stage03.coordinate_types | 186 | 0 |
| stage03.ship_geometry | 88,484 | 0 |
| stage03.empty_rejected_placements | 122 | 0 |
| stage03.overlap_atomicity | 5,851 | 0 |
| stage03.full_fleet_copy | 224 | 0 |
| stage04.board_combat | 116 | 0 |
| stage04.deployment_start | 41 | 0 |
| stage04.turn_rejections_history | 93 | 0 |
| stage04.hidden_information | 36 | 0 |
| stage04.victory_reset | 692 | 0 |
| stage04.shuffled_games | 112,629 | 0 |
| stage05.all_individual_placements | 177,922 | 0 |
| stage05.invalid_input_partitions | 2,589 | 0 |
| stage05.all_ordered_placement_pairs | 5,659,165 | 0 |
| stage05.complete_fleet_placement_orders | 7,441 | 0 |
| stage05.all_segment_hit_orders | 1,794,403 | 0 |
| stage05.every_victory_order | 39,483 | 0 |
| stage05.varied_layout_model_games | 7,546,846 | 0 |
| Total | 15,436,323 | 0 |

```text
Regression summary: 18 cases, 0 failed cases, 15436323 checks, 0 failures
```

- 1,440 candidate single placements (760 legal, 680 rejected), including both
  orientations and all five identities, on the board and one-cell halo.
- 577,600 ordered pairs: 421,928 legal, 38,072 overlaps, 117,600 duplicates.
- 240 complete fleet deployment orders on two fixtures.
- 20,040 segment-hit permutations, with 91,920 immediate repeat rejections.
- 240 ship-sinking order games (120 per winning side).
- 32 varied-layout model games, 5,931 accepted moves, 5,867 injected repeated
  shots, 15 human wins and 17 computer wins.
- 64 retained Stage 4 fixture games, 38 human wins and 26 computer wins.
  Their sequence now uses the common explicitly specified shuffle, explaining
  the changed totals from the prior Stage 4 verification report. These
  simulations do not exercise an actual AI.

Individual suite selections were also run successfully: stage03 (94,867),
stage04 (113,607), stage05 (15,227,849). --list and --help printed the expected
information, and invalid and empty suite selectors returned exit status 1.

## Negative controls (temporary deliberately faulty copies)

To confirm assertions report failures rather than merely succeeding, two
temporary isolated copies of the production core were compiled in Release
with NDEBUG and a single intentional fault each. The supplied production
source was not modified.

| Deliberate fault | Selected suite | Observed result |
|---|---|---|
| Disable overlapping-ship rejection | stage03 | Exit 1; 510 failed checks in one case. |
| Disable repeated-shot rejection | stage04 | Exit 1; 22 failed checks in two cases. |

Only the clean, original engine source is included in the ZIP.

## Outstanding target-platform checks

The verification host did not have CMake or Qt development tools installed.
As a result, CMake generation, CTest integration, the GUI smoke test and
actual Qt builds were not executed here. The target native Windows and Ubuntu
Qt Debug and Release builds remain pending. Instructions are provided in the
root README. The source graph for the independent headless core has been
verified by building without any GUI source directory.

The finite single-placement and pair-placement domains are exhaustive.
All possible complete fleet layouts, arbitrary integer values and full battle
histories are not enumerated. The test counts are assertion executions, not
proof of absence of all defects.
