# Naval Battle — Software Requirements Specification (SRS)

| Document property | Value |
|---|---|
| Project | Naval Battle (working title) |
| Development stage | Stage 01 — Requirements and specification |
| Revision | 0.1 |
| Date | 20 December 2026 |
| Status | Draft for approval |
| Target platforms | Microsoft Windows 11 and Ubuntu Linux 24.04 LTS |
| Implementation | C++17, Qt 6 Widgets and CMake |

## 1. Purpose and scope

Naval Battle shall be an original desktop turn-based naval strategy game in which one human player competes against one computer-controlled opponent on two hidden fleets.

The project shall also serve as an educational demonstration of incremental software development, object-oriented design, graphical programming, artificial intelligence, automated testing and version control. Each development stage shall produce an independently reviewable increment.

This specification defines the intended requirements for the first complete release (v1.0). Stage 01 itself delivers this document, not executable software. Requirements are identified so that later implementations and tests can be traced back to them.

The platforms, human-versus-computer mode and Qt 6 requirement have been requested by the project owner. The remaining engineering choices and rule details below are proposed for approval. The words **shall**, **should** and **may** indicate mandatory requirements after approval, recommendations and optional extensions respectively.

### 1.1 In scope

- A single-player game against the computer, entirely offline.
- A graphical interface with two naval boards and interactive fleet deployment.
- Correct game rules, turn management, hit/miss feedback and victory detection.
- Three selectable computer difficulty levels.
- Game saving and resumption, preferences, game history and statistics.
- Automated tests, AI benchmarking and builds for both target platforms.
- Original visual design, graphics and audio, with accessible alternatives to colour-only information.

### 1.2 Out of scope for v1.0

- Network or online multiplayer, accounts, remote servers and cloud storage.
- Simultaneous salvo fire, moving ships, special weapons or additional fleet variants.
- Mobile and browser versions.
- Commercial purchases, advertisements and third-party telemetry.
- Machine learning as a required AI implementation; an experimental extension may be considered after the conventional AI has been evaluated.

## 2. Game rules

### 2.1 Boards and coordinates

| ID | Requirement |
|---|---|
| GR-01 | Each player shall have a separate 10 × 10 board containing 100 squares. |
| GR-02 | The graphical rows shall be labelled A–J from top to bottom and columns 1–10 from left to right. A1 denotes the top-left square and J10 the bottom-right square. |
| GR-03 | The human player shall see their own fleet and recorded shots on both boards, but no unhit enemy ship squares during play. |
| GR-04 | Internal coordinates should use zero-based row and column indices (0–9); conversion to user-facing labels shall be handled consistently. |

Each board contains one fleet:

| Ship type | Length (squares) | Quantity | Total occupied squares |
|---|---:|---:|---:|
| Aircraft carrier | 5 | 1 | 5 |
| Battleship | 4 | 1 | 4 |
| Cruiser | 3 | 1 | 3 |
| Submarine | 3 | 1 | 3 |
| Destroyer | 2 | 1 | 2 |
| **Total** | | **5** | **17** |

A fully deployed fleet therefore occupies 17 squares; the remaining 83 squares contain water.

### 2.2 Fleet deployment

| ID | Requirement |
|---|---|
| GR-05 | Both players shall deploy exactly the five ships specified above before combat begins. |
| GR-06 | Ships shall occupy consecutive squares, horizontally or vertically. Diagonal or discontinuous placement is prohibited. |
| GR-07 | Every square of a ship shall be within the board. No two ships may overlap. |
| GR-08 | Ships may touch side-to-side, end-to-end or diagonally, but shall remain distinct ships. This is a proposed rule; no adjacency exclusion zone is imposed. |
| GR-09 | The human player shall be able to place, rotate, remove and reposition ships before the battle begins. Removing a ship returns it to the undeployed fleet. |
| GR-10 | The human player shall be able to request automatic deployment of the complete fleet. The computer shall deploy its own fleet automatically. All generated fleets shall obey the same placement rules as manually deployed fleets. |
| GR-11 | The Start Battle action shall be unavailable until the human fleet is complete and valid. Ship positions shall not change once combat begins. |

The deployment preview shall identify invalid placements without modifying an existing valid arrangement when an attempted placement fails. Automatic deployment may generate randomized valid layouts; equal probability for all mathematically possible layouts is not required.

### 2.3 Combat and turns

| ID | Requirement |
|---|---|
| GR-12 | The human player shall take the first turn in each new battle. |
| GR-13 | Each turn shall consist of exactly one valid shot at an untargeted square of the opponent's board. |
| GR-14 | A shot at water shall be recorded as a miss. A shot at an unhit ship square shall be recorded as a hit. |
| GR-15 | A ship shall be considered sunk immediately when all its occupied squares have been hit. Its identity and length shall be reported. All its hit squares may then be rendered as sunk. |
| GR-16 | Turns shall alternate after every valid non-winning shot, regardless of whether it is a hit or a miss. There is no bonus shot for scoring a hit. |
| GR-17 | A repeated shot, out-of-range coordinate or shot attempted out of turn shall be rejected without changing the battle state or consuming a turn. |
| GR-18 | The player who sinks all five ships of the opposing fleet shall win immediately. No further computer or human shot shall be executed after this point. A draw is not possible under these rules. |
| GR-19 | The game shall announce the winner and reveal both complete fleets when the battle ends. |
| GR-20 | No neighbouring squares shall be automatically marked as misses when a ship sinks. Only explicitly fired shots shall count as attempts. |
| GR-21 | For a ship sunk by either player, the coordinates of that ship's occupied squares shall be available to the shooting player's targeting history; this shall not disclose any unhit ship. |

### 2.4 Game lifecycle

The permitted high-level sequence is:

```text
New game / difficulty selection
              |
              v
       Fleet deployment
              |
        Start Battle
              |
              v
        Human turn <-----------------+
              |                      |
       Valid shot                    |
              |                      |
       Victory? -- yes --> Game over |
              | no                   |
              v                      |
       Computer turn                 |
              |                      |
       Valid shot                    |
              |                      |
       Victory? -- yes --> Game over |
              | no                   |
              +----------------------+
```

| ID | Requirement |
|---|---|
| GR-22 | User firing controls shall be enabled only during a human turn. |
| GR-23 | Starting or restarting a game shall reset both boards, fleets, shot history and turn state. If an unfinished game would be discarded, confirmation shall be requested. |
| GR-24 | If a computer action is deferred for presentation purposes, its pending action shall be cancelled or rendered harmless when the current game is replaced, closed or completed. |

## 3. Graphical user interface

The primary interface shall use an original visual design implemented with Qt 6 Widgets.

### 3.1 Proposed window layout

```text
+------------------------------------------------------------------+
| Game    Settings    Help                                         |
+------------------------------------------------------------------+
| Naval Battle                Difficulty: Medium                   |
| Your turn                                                        |
|                                                                  |
|       YOUR FLEET                    ENEMY WATERS                 |
|      1 2 ... 10                     1 2 ... 10                   |
|    A +---------+                  A +---------+                  |
|    B |         |                  B |         |                  |
|      | 10 x 10 |                    | 10 x 10 |                  |
|    J +---------+                  J +---------+                  |
|                                                                  |
| Your ships remaining: 5          Enemy ships remaining: 5        |
|                                                                  |
| Deployment controls (during setup) / Battle log (during play)    |
+------------------------------------------------------------------+
```

The layout is conceptual, not a requirement for pixel-perfect positioning or a reproduction of another game's interface.

| ID | Requirement |
|---|---|
| UI-01 | The main window shall display the human board on the left and the opponent board on the right at the normal desktop window size. |
| UI-02 | Each board shall display labelled square cells and visually distinguish unknown or unfired positions, own intact ships, misses, hits and sunk ships, as applicable. Hit and miss states shall also use different symbols or shapes so they are not distinguished solely by colour. |
| UI-03 | During deployment the interface shall show undeployed ships, their lengths, selected ship, orientation, placement preview, automatic deployment, clear/reset placement and Start Battle controls. |
| UI-04 | The human shall be able to select a ship, rotate it between horizontal and vertical, and place it using mouse interaction. Clear and reposition operations shall be available. |
| UI-05 | During battle the player shall be able to fire by selecting an unfired square on the opponent board. Already targeted squares and the human's own board shall not accept firing actions. |
| UI-06 | The interface shall report the current game phase or turn, remaining ship counts for both players, shot results and final winner. |
| UI-07 | A chronological battle log shall report the acting player, target coordinate and outcome, including ship sink announcements. |
| UI-08 | The Game menu shall provide New Game, Save Game, Load Game, Restart and Exit. Actions not valid in the current state shall be disabled or clearly explained. |
| UI-09 | The Settings menu or dialog shall offer difficulty selection for new games, and at least a sound on/off setting if sound is included. Difficulty shall remain fixed for an ongoing battle. |
| UI-10 | The Help menu shall provide game rules and an About dialog with application name and version. |
| UI-11 | The window shall remain usable when resized, within documented minimum dimensions; its boards shall maintain square cells. |
| UI-12 | The application shall initially use English text. User-facing strings should be prepared for later Qt translation rather than embedded in game logic. |
| UI-13 | The application should support intuitive keyboard navigation and accessible names for major controls and board coordinates. |
| UI-14 | Original, optional visual and sound effects may enhance feedback but shall not alter game rules, block input indefinitely or be necessary to understand outcomes. |

## 4. Computer opponent

### 4.1 Information available to the computer

| ID | Requirement |
|---|---|
| AI-01 | The computer shall fire according to the selected strategy using only information that would also be available to a human attacker. |
| AI-02 | Targeting input shall be limited to board dimensions, fleet composition, public shot history, hit/miss/sunk outcomes and known remaining ship types. The strategy shall not inspect the opponent's undiscovered ship coordinates, internal board contents or random deployment seed. |
| AI-03 | The computer shall never fire outside the board or repeat a previous shot. It shall submit its shot to the same rules engine used for human shots. |
| AI-04 | Every strategy shall be able to select a remaining valid square while the battle is ongoing. A fixed test seed shall be supported in tests to reproduce random decisions. |

### 4.2 Difficulty levels and strategies

| Level | ID | Required behaviour |
|---|---|---|
| Easy | AI-05 | Select randomly from all untargeted squares. No special preference for squares adjacent to hits. |
| Medium | AI-06 | Use hunt mode to find ships and target mode to investigate orthogonally adjacent squares following a hit. Prefer the inferred orientation where supported by evidence; account for unresolved hits and the confirmed identity of sunk ships. |
| Hard | AI-07 | Generate legal hypothetical placements for remaining ship types using known shot history. Score candidate untargeted squares by compatible placement counts and prioritize better-supported targets. Break ties using controlled random selection. |

Because the proposed rules permit ships to touch, adjacency to a hit is not proof that the corresponding squares belong to the same ship. The Medium and Hard strategies must not permanently discard a possible target merely because a neighbouring ship has sunk.

A hard-mode placement-count score is a heuristic: without a specified fleet-placement probability distribution and full joint enumeration, it is not necessarily an exact posterior probability. No claim of optimal play or guaranteed victory is made.

### 4.3 Evaluation

| ID | Requirement |
|---|---|
| AI-08 | A non-graphical simulation mode or separate test executable shall support many automated computer-versus-computer battles and repeatable seed configurations. |
| AI-09 | Benchmark reports shall include strategy pairings, number of games, win rate, mean shots to victory and decision execution time. Starting-player advantage shall be controlled by exchanging sides or equivalent balanced comparisons in benchmarks. |
| AI-10 | Comparisons should also evaluate each strategy against identical randomized target fleets to isolate targeting quality. Performance claims shall be based on observed results, not assumptions. |

An optional future experimental stage may implement machine learning and compare it to these baselines. It is not a v1.0 release condition.

## 5. Architectural and implementation constraints

| ID | Requirement |
|---|---|
| AR-01 | Use C++17 as the proposed language baseline, Qt 6 Widgets for the desktop interface and CMake for builds. |
| AR-02 | Support Windows 11 and Ubuntu Linux 24.04 LTS natively. The minimum supported Qt 6 minor version and exact tested compiler versions shall be recorded in Stage 02 after checking available toolchains. |
| AR-03 | Keep the core game logic independent of the GUI. The engine shall be testable without opening a graphical window. |
| AR-04 | Both platforms shall use the same game rules, file format and common source code. Platform-specific code shall be limited and justified. |
| AR-05 | Use Qt and standard C++ facilities where practical; introduce external dependencies only after explicit approval. Qt Test is acceptable as part of the Qt toolchain. |
| AR-06 | The rules engine shall be the authoritative owner of game state. Graphical widgets shall render and request actions, not duplicate or bypass authoritative rules. |
| AR-07 | A strategy interface and restricted shot-history view shall separate computer targeting from hidden opponent state. |
| AR-08 | Represent stored game data separately from widgets and transient presentation effects. |
| AR-09 | Maintain readable, consistently formatted source code with meaningful class and function names and comments where intent or algorithms need explanation. |

### 5.1 Proposed logical components

These are tentative design components, not a frozen class API. Detailed class design belongs to the implementation stages.

| Component | Responsibility |
|---|---|
| Coordinate / ShipType / CellState | Basic domain types and coordinate validation. |
| Ship | Ship identity, occupied coordinates and damage-related information, without duplicated inconsistent state. |
| Board | Deployment, occupancy and recorded shots. |
| GameEngine | Game lifecycle, valid moves, turn transitions and victory. |
| TargetingView / ComputerStrategy | Read-only targeting information and interchangeable Easy, Medium and Hard shot selection. |
| BoardWidget | Reusable visual board, placement previews and coordinate-selection signals. |
| MainWindow | Overall layout, menus, game interaction and event presentation. |
| Persistence | Save schema, loading, validation and preferences. |
| Tests / AI benchmark | Rules verification and repeatable headless evaluation. |

Proposed dependency direction:

```text
MainWindow / BoardWidget -----------------> GameEngine
                                              |
                                              v
                                           Board / Ship / Types
                                              ^
                                              |
Computer Strategy --> TargetingView ----------+
```

The targeting view exposes only public attack observations, not unrestricted Board access. The engine shall bind the view to the attacking side, validate the proposed coordinate and apply the move.

### 5.2 Proposed repository structure

```text
naval-battle/
  CMakeLists.txt
  README.md
  CHANGELOG.md
  .gitignore
  docs/
    requirements.md
  src/
    core/
    ai/
    gui/
    persistence/
    main.cpp
  resources/
  tests/
  benchmarks/
```

The final directory organization may evolve in later stages as independently testable modules emerge. Git shall exclude generated build trees, editor-specific transient files and compiled artifacts.

## 6. Persistence and statistics

These features are scheduled for Stage 12 rather than the first playable increment.

| ID | Requirement |
|---|---|
| PS-01 | Save and resume an in-progress battle at a stable turn boundary, and preserve both boards, complete fleets, shot history, turn, and difficulty. Unexecuted presentation delays shall not create duplicate shots. |
| PS-02 | Loading shall reproduce the saved battle state exactly and allow normal play to continue; deterministic preservation of future random outcomes requires storing equivalent RNG state or seed/progression if adopted. |
| PS-03 | Save files shall be versioned and validated for supported schema, legal placement, valid shots, correct state transitions and consistency before replacing the active game. |
| PS-04 | Failed save/load operations shall show a useful error and preserve the current valid game. Save writes should be atomic. |
| PS-05 | Persist user preferences locally without creating any account or requiring online access. |
| PS-06 | Maintain local statistics for completed battles: wins, losses, games played, shots fired by difficulty and relevant totals; do not count abandoned games as wins or losses. |
| PS-07 | Save files are local and not intended to enforce secrecy against a person inspecting or editing their own files. The in-game GUI and AI must nevertheless respect hidden information. |

JSON is a proposed human-readable game-save format, and Qt settings facilities are proposed for local preferences. The exact format and schema will be agreed before implementation.

## 7. Non-functional requirements

| ID | Requirement |
|---|---|
| NF-01 | The application shall function without network connectivity, a user account or server. |
| NF-02 | The UI shall remain responsive during gameplay and shall not block indefinitely while calculating a computer move. Any cosmetic delay shall be distinct from AI computation time. |
| NF-03 | Runtimes of computer decisions shall be measured. A provisional target is no more than 250 ms for each normal hard-mode decision on the documented development reference machine, excluding cosmetic delays. Any revised performance threshold shall be documented using benchmark evidence. |
| NF-04 | Invalid inputs and invalid loaded files shall be handled without corrupting the current game or causing an unhandled application failure. |
| NF-05 | The software shall support normal game-window closure and restarting without stale callbacks, duplicate actions or residual board state. |
| NF-06 | The source, tests and documentation shall be version controlled. Each completed stage shall have a change summary, build instructions, test outcomes, known limitations and a concise commit message. |
| NF-07 | Visual and audio assets shall be original or appropriately licensed; third-party asset notices shall be included if such assets are approved and used. |
| NF-08 | Platform build instructions shall identify the Qt version, compiler, CMake version and supported commands used to verify each release. |

## 8. Acceptance criteria and test plan

The following tests describe the expected behaviour and are not reports of executed tests.

| Test | Related requirements | Expected result |
|---|---|---|
| AT-01 — Valid deployment | GR-01–07 | A 10 × 10 board contains five correctly sized, distinct, non-overlapping ships occupying exactly 17 squares. |
| AT-02 — Invalid deployment | GR-06–09 | Outside-board, overlapping and diagonal placements fail without corrupting existing placement; touching but non-overlapping ships succeed. Test boundary placements at A1 and J10. |
| AT-03 — Start control | GR-05, GR-11, UI-03 | A partial fleet cannot start a battle. A complete legal fleet can. |
| AT-04 — Random deployment | GR-05–10 | Across many seeded runs, every automatically placed fleet is complete, legal and consistent. |
| AT-05 — Hit and miss | GR-12–16 | Correct result is recorded, ship damage changes only on a hit and the turn alternates on either outcome. |
| AT-06 — Rejected shot | GR-17, GR-22 | Repeated, out-of-bounds and wrong-turn shots do not consume a turn or modify game state. |
| AT-07 — Ship sinking | GR-15, GR-20–21 | A ship sinks on its final distinct hit; exact ship identity is reported, its hit squares are known, and neighbouring squares are not auto-targeted. |
| AT-08 — Victory | GR-18–19 | The 17th distinct hit on the opposing fleet triggers immediate victory, reveal and input lockout; no retaliation follows. |
| AT-09 — Hidden information | GR-03, AI-01–03, AR-07 | Enemy unhit locations are not visible to the human or computer strategy; a strategy can be exercised with only known observations. |
| AT-10 — AI legality | AI-03–07 | All strategies repeatedly select valid, untried coordinates and correctly retain unresolved hits, including touching ships. |
| AT-11 — Restart/lifecycle | GR-23–24, NF-05 | Confirmation protects a game in progress; new games contain fresh state; an old scheduled computer move cannot affect a new battle. |
| AT-12 — Save/Load | PS-01–04, PS-07 | Save a partially played game and load it without losing or altering the state; an invalid or unsupported save is rejected without replacing the current game. |
| AT-13 — Statistics/preferences | PS-05–06 | Preferences persist across restarts; completed games are counted exactly once; abandoned games do not affect win/loss totals. |
| AT-14 — UI and resizing | UI-01–14 | All required controls work in their permitted game phases and statuses are readable, including non-colour hit/miss indicators. |
| AT-15 — Benchmarks | AI-08–10, NF-03 | Seeded simulation runs complete; results and execution environment are recorded, including balanced comparisons and performance. |
| AT-16 — Cross-platform build | AR-01–05, NF-01, NF-08 | Build, launch and test the same approved source revision on Windows and Ubuntu; play a complete offline battle on each. |
| AT-17 — Packaging and documentation | NF-06–08 | Release contains reproducible build instructions, runnable platform packages, rules and user guide, and appropriate notices. |

The project shall include unit tests for board and game rules, integrated tests for game transitions and saves, repeatable AI tests, and manual or automated GUI checks on both platforms. The final release is accepted only after all mandatory requirements applicable to v1.0 pass or any exception is explicitly approved and recorded.

## 9. Planned development increments

| Stage | Main deliverable | Acceptance gate |
|---|---|---|
| 01 | Approved requirements specification | Decisions in Section 10 reviewed; no code required. |
| 02 | Qt 6/CMake project skeleton and Git baseline | Same skeleton builds and launches on target platforms. |
| 03 | Core coordinate, ship and board types | Basic placement and data-structure tests. |
| 04 | Complete rules engine | Headless tests covering combat and game states. |
| 05 | Regression tests for the game engine | Automated rule and edge-case test suite passes. |
| 06 | Graphical board widgets | Correct board layout, rendering and coordinate events. |
| 07 | Human fleet deployment interface | Valid manual and automatic setup. |
| 08 | First fully playable game with Easy AI | End-to-end battle completes correctly. |
| 09 | Medium AI | Reproducible hunt/target tests. |
| 10 | Hard AI | Probability-heuristic correctness/legality tests. |
| 11 | Difficulty selection and benchmark suite | Documented repeatable measurements. |
| 12 | Save/resume, preferences and statistics | Persistence and lifecycle tests. |
| 13 | Original visual/audio polish | Usability and feedback verified. |
| 14 | Cross-platform release v1.0.0 | Release acceptance and documentation. |

Tests shall begin with the corresponding features rather than being deferred exclusively to Stage 05.

## 10. Proposed decisions for owner approval

The following defaults are recommended to reduce complexity while producing a complete and extensible first release.

| Decision | Recommended baseline |
|---|---|
| Project name | Naval Battle (working title; rename if desired). |
| Fleet | Five ships of lengths 5, 4, 3, 3 and 2. |
| Adjacency | Permit ships to touch, prohibit overlap. |
| First turn | Human player. |
| Turn rule | Alternate after each valid shot; no extra shot on hit. |
| Ship sinking | Announce identity and mark the sunk ship's known squares. |
| Post-battle reveal | Reveal both fleets. |
| Difficulty | Easy, Medium, Hard; Medium preselected for new games once implemented. |
| Interaction | Qt Widgets desktop interface, mouse-first placement and firing, with keyboard accessibility improvements. |
| Language and tooling | C++17, CMake, Qt 6 Widgets, Qt Creator compatible; verify minimum Qt minor version and toolchains during Stage 02. |
| Persistence | Local versioned save file and preferences; implement in Stage 12. |
| Initial interface language | English; translation-ready. |
| Machine learning | Optional later experiment, not required for v1.0. |

## 11. Development process and approval

At the start of each stage we shall agree on its scope and review the proposed design. The implementation shall then be built and tested using available toolchains. Test results must distinguish tests actually executed, tests pending on the other platform and known limitations.

The project owner shall independently evaluate each increment, report problems, approve any necessary revisions and authorize proceeding to the next stage. Source changes, comments and commit messages shall correspond to the agreed increment. The specification may be revised through explicit, documented change decisions rather than silent changes in behaviour.

**Stage 01 exit criterion:** Approval of this SRS (or a revised version), including the proposed choices in Section 10. Stage 02 may then begin with the empty C++/Qt application skeleton.

## 12. Revision history

| Revision | Date | Change |
|---|---|---|
| 0.1 | 20 December 2026 | Initial requirements draft based on the project discussion. No implementation or test execution has been performed. |

