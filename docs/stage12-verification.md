# Stage 12 verification — v0.12.0 (20 December 2026)

## Baseline and source audit

Authoritative attachment: Battleships_Stage11_v0.11.0_Source(1).zip.
SHA-256: 8b1f2b9b154d6fe8b80fab80678df9a0494f6bed7245644b3ac90d57e24db43b.

All src/core and src/ai production files, the benchmark and its results,
and the Stage 11 JSON save and history implementation are byte-for-byte
identical to the supplied baseline. The only deleted file is the obsolete
`resources/.gitkeep`: it is now superseded by actual resources.
The previous 16 CTest entries remain, and all prior test bodies are
retained except for updating the catalog count from 164 to 175 IDs.
All 175 IDs match between languages and are referenced by production GUI
code. The new source files separate artwork, animation, roster, sound and
settings dialog functionality.

## Native Linux verification

Debian 13 x86-64; GCC 14.2.0; CMake 3.31.6; Qt 6.8.2 Widgets and Multimedia.
Separate Debug and Release builds with -Wall -Wextra -Wpedantic -Werror.

| Test entry | Debug | Release |
|---|---|---|
| stage11_benchmark_smoke | PASS | PASS |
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
| stage10a_i18n_gui | PASS | PASS |
| stage11_management | PASS | PASS |
| stage12_audiovisual | PASS | PASS |
| stage02_smoke | PASS | PASS |
| Total | 17/17 | 17/17 |

Stage 12 adds six cases, 255 checks, zero failures in each configuration.
The new cases verify all embedded PNG/WAV resources, animation lifetime and
bounds, audio cue requests (including both final outcomes), cancellation,
mute and volume, settings dialog acceptance/rejection and persistence,
identical seeded battles with motion on and off, and final reveal through
the actual GUI. The preview run adds one successful image-save assertion.

## Source-graph isolation

A physically separate source copy contained only CMakeLists.txt, src/core,
src/ai, the standard C++ benchmark and seven headless test suites plus
shared harness and fixtures. No Qt GUI, persistence, translations, assets,
tools or application entry point were present. BATTLESHIPS_BUILD_GUI=OFF
compiled independently in Debug and Release and passed 8/8 CTest entries
in each case. ldd confirmed no Qt dependency for the headless regression
and benchmark executables. Source archive contains no build artifacts.

## Limitations and acceptance on target desktops

- Native Windows/MinGW or MSVC and a native Ubuntu desktop were not
  available here; these builds need the user's normal Qt 6 kit.
- Qt Multimedia was compiled and its real backend initialized on Linux.
  The container had no accessible PulseAudio output or physical sound
  device. All WAV assets were validated as nonempty signed 16-bit mono
  PCM at 44.1 kHz, and the real audio controller's cue routing, delayed
  requests, preferences and cancellation were verified, but whether sound
  is physically audible, the subjective mix and loop transition need a
  manual listening test on a target desktop. Missing audio never blocks play.
- GUI tests and the preview use Qt's offscreen platform. Inspect the
  layout and pointer interaction on a normal desktop at the user's DPI.
- No changes were made to the engine, difficulty policies or save schema.
  Original ship portraits, water and effects are intentionally stylized,
  not photographs or copied graphics.

For a desktop acceptance test, install the Qt Multimedia component,
launch a game, select each preference, place a fleet, make a valid and an
invalid move, hit and sink a ship, and complete the game. Listen for the
correct cue, check that mute and zero volume silence the cues, and enable
and disable the optional ocean loop. Turn animation off and verify that the
same permanent markers remain; restart and resume to check that old effects
are not replayed. Change between English and Turkish and reopen preferences.
