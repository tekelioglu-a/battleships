# Changelog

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
