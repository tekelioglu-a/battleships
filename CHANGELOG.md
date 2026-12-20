# Changelog

## 0.13.0 — Stage 13 (20 December 2026)

- Add optional CMake installation rules and platform-native packaging.
- Deploy Qt and compiler runtimes with the Windows MSI; wrap it in a setup EXE.
- Build a Debian package with automatically calculated library dependencies.
- Install a Linux desktop menu entry and original application icon.
- Build and test Debug and Release in isolated GitHub Actions jobs.
- Preserve the game engine, visual assets, preferences and translations.
- Fix the Windows compact-layout minimum-width regression; a visible-page
  stack and shrinkable roster, selector and scrollable log keep VGA usable.

## 0.12.1 — Stage 12 maintenance update (20 December 2026)

- Fit the initial client to the available screen, conserve vertical space,
  and enlarge equal square boards without changing coordinates or rules.
- Increase small-scale visual distinction of battleship, cruiser, submarine
  and destroyer artwork; preserve carrier, ocean, effects and all sounds.
- Keep the full scrollable battle log and fit the informational dialogs on VGA.
- Use Amiral Battı in Turkish and add Karen Büyükaşıkoğlu, (C) 2026, to both About translations.
- Add bilingual compact layout, real gameplay, dialog and credit regression.

## 0.12.0 — Stage 12 (20 December 2026)

- Bundle five original overhead ship sprites, an ocean texture, three impact textures and ten synthesized WAV files.
- Add fleet portraits, active-board highlighting, latest-shot brackets, and nonblocking placement, impact and game-result animations.
- Add Qt Multimedia sound cues and optional quiet ocean ambience.
- Add localized audio/visual settings with master volume, sound mute and reduced motion; persist them in the existing INI file.
- Add resource, animation, audio routing, settings and deterministic gameplay regression.
- Remove the obsolete resources/.gitkeep placeholder.

The standard C++ core, AI production code and session/history format remain unchanged.

## 0.11.0 — Stage 11 (20 December 2026)

- Add standalone seeded AI benchmarking with 6,000 balanced full games and
  3,000 identical-fleet trials, decision timings and sample variability.
- Add versioned JSON Save/Resume, validated replay, atomic file replacement,
  restored RNG streams, and same-fleet Restart Battle.
- Add persistent difficulty selection, completed-game history with deduplication
  and per-difficulty statistics; retain bilingual interface.
- Add benchmark smoke and storage/GUI management regression.
- Remove the now-unneeded benchmarks/.gitkeep placeholder.

Core and AI production sources remain byte-for-byte identical to Stage 10a.

## 0.10.1 — Stage 10a (20 December 2026)

- Add separate UTF-8 English and Turkish TS 2.1 XML catalogs with 132 stable IDs.
- Add Settings > Language, immediate retranslation and persistent QSettings preference.
- Retranslate deployment, gameplay, existing shot history, help and heatmap without
  modifying game engine or AI state.
- Embed catalogs as Qt resources and validate ID/placeholder consistency.
- Add bilingual GUI regression covering language changes and persistence.

No source files removed; all core and AI production files remain identical.

## 0.10.0 — Stage 10 (20 December 2026)

- Extend Hard placement analysis with compatible and hit-supporting placement
  counts per surviving identity, and centralize the active score map on the
  same analysis object used by the strategy and graphical inspector.
- Add modeless Hard-only computer targeting heatmap with live and pre-shot
  observations, all/active/hit-supported display modes, tested-cell markers,
  relative colour scale, and actual selected coordinate.
- Verify exact combinatorial counts using an independent run-length window
  oracle, exhaustive ternary patterns and seeded full real games.
- Verify actual GUI score maps and selections across battle turns, close/reopen,
  and new game. Retain existing game rules, strategies and seeded behavior.

No tracked source files removed. Native Windows/Ubuntu desktop verification is pending.

## 0.9.0 — Stage 9 (20 December 2026)

- Add Medium checkerboard hunt and unresolved-hit neighbour/orientation targeting.
- Add Hard compatible-placement scoring for remaining ship identities, with
  hit-supported placement priority and unbiased random tie-breaking.
- Share legal candidate filtering and tie selection among the three strategies;
  retain Easy uniform random behaviour and all existing game rules.
- Add Settings > Difficulty exclusive selection, Medium initial default, visible
  level and battle lock. Retain selected level on New Game.
- Add five headless AI cases including identical-fleet and paired benchmarks,
  and three additional GUI cases through the shared combat test executable.
- Preserve all ten core production files and the previous GUI board implementation.

No tracked source files removed. Windows and target Ubuntu desktop builds remain pending.

## 0.8.0 — Stage 8 (20 December 2026)

- Connect enemy board clicks to GameEngine::fire and render accepted human and
  computer shots, sunk ships and remaining counts.
- Add a Qt-independent computer strategy interface and uniform Easy strategy
  restricted to untargeted cells in public observations.
- Add a single-shot Qt timer and guard computer callbacks during reset, modal
  confirmation, game over and closure.
- Present turn status, chronological shot log, victory/defeat and authorized
  reveal of both fleets. Retain Stage 7 placement and all production core code.
- Add random-policy and full-game regressions, including both GUI winners,
  repeated/out-of-turn attempts and timer lifecycle. All nine CTest entries
  pass in native Linux Qt Debug and Release.

Remove the redundant `src/ai/.gitkeep`; the directory now has real files.

## 0.7.0 — Stage 7 (20 December 2026)

- Replace the Stage 6 sample with a live, initially empty deployment GameEngine.
- Add ship selection, horizontal/vertical rotation including R shortcut,
  engine-validated previews, placement and atomic repositioning/removal.
- Add randomized complete-fleet generation through the existing placement
  validator; shared by human auto-placement and hidden computer setup.
- Enable Start Battle only after full human placement; auto-deploy opponent,
  start the real engine and lock fleet controls. Firing and AI are Stage 8.
- Enable New Game with discard confirmation; add clear/replace controls.
- Add three core and three GUI deployment cases, retain all earlier engine
  checks and adapt the existing Stage 6 window/Stage 2 smoke checks to the live UI.
- Verify 15,905,562 assertion checks plus the GUI smoke test in Linux Qt
  Debug and Release. Native Windows and Ubuntu target builds remain pending.

Removed the temporary demonstration arrangements and shot sequence from the
controller. No tracked source files were deleted. Existing strict placement
and combat behavior, including targeting secrecy, is preserved.

## 0.6.0 — Stage 6 (20 December 2026)

- Add one reusable Qt BoardWidget class and present separate human and enemy
  instances with equal-stretch layout, square cells and coordinate labels.
- Draw continuous horizontal/vertical ship hulls, hit crosses, miss rings,
  and differentiated sunk hulls using QPainter.
- Use detached owner snapshots and sanitized enemy targeting snapshots only.
- Report mouse hover, left click and pointer exit via coordinate signals;
  show coordinate/status feedback in MainWindow without changing game state.
- Replace the old central label with an explicitly labelled engine-generated
  board demonstration; retain the Game/Help menus and disabled New Game action.
- Build common GUI sources in battleships_widgets; add four graphical test
  cases (2,959 checks) and retain all existing core and smoke tests.
- Verify native Linux full Qt Debug and Release builds and offscreen CTest
  suites; Windows and target Ubuntu desktop verification remain pending.

The eight core files and existing engine regression tests are unchanged.
No tracked source files are removed. Interactive fleet deployment is Stage 7.

## 0.5.0 — Stage 5 (20 December 2026)

- Consolidate the existing regression suites into one named-case runner with
  shared always-on checks and deterministic, independent fixtures.
- Add exhaustive individual deployment, ordered placement pairs, sinking
  permutations, fleet deployment and victory orders, extreme inputs and
  varied-layout model games.
- Retain previous CTest names, add stage05_exhaustive and preserve GUI smoke.
- Replace the two prior test executable targets with battleships_regression_tests.
- Preserve all production core files; update only GUI stage labels and
  documentation.
- Independently verify Debug, Release and ASan/UBSan runs; each passes all 18
  cases and 15,436,323 checks.

No tracked source files removed. CMake/Qt builds on the target Windows and
Ubuntu environments remain to be verified.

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
