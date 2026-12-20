# Changelog

## 0.4.0 — Stage 4 (20 December 2026)

- Retain Stage 3 placement rules and immutable ship geometry.
- Add independent incoming shot marks, derived miss/hit/sunk states and
  surviving fleet counts; reject invalid or repeated shots.
- Add GameEngine owning both boards, deployment/start/reset lifecycle,
  human-first turn alternation and immediate victory.
- Add detached sanitized targeting views, sunk ship announcements,
  accepted-move history and a finished-game reveal.
- Add comprehensive headless rules tests including both winners,
  maximal-length combat, deterministic seeded fixture simulations and
  prior placement regression.
- Preserve the existing Qt window and GUI smoke test; update stage labels,
  CMake and documentation.

Interactive deployment, board graphics and opponent strategies remain
later stages. No new obsolete files were identified.

## 0.3.0 — Stage 3 (20 December 2026)

- Implement the independent C++17 board model: coordinates, fleet types,
  validated ship geometry, placement, cell inspection and fleet counts.
- Use a canonical five-slot fleet array; derive 10 × 10 occupancy snapshots.
- Reject invalid, duplicate, overlapping and out-of-bounds deployments without
  modifying the board; preserve legal touching ships.
- Add exhaustive headless model tests and a GUI-optional CMake build.
- Retain the Stage 2 desktop interface and smoke test, deriving Help numbers
  from the model and updating version/stage labels.
- Document API, architecture, test coverage and verification limitations.
- Remove obsolete src/core/.gitkeep.

Combat, game turns, damage, AI and graphical boards are not implemented yet.

## 0.2.0 — Stage 2 (20 December 2026)

- Add the CMake/C++17 Qt 6 Widgets application skeleton.
- Create the initial MainWindow, Game and Help menus, rules and About dialogs.
- Add a smoke test, source directories and Git ignore rules.
- Document Windows and Linux build and test procedures.

No board, deployment, combat logic or computer opponent is implemented yet.
