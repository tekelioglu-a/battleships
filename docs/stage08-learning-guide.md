# Stage 8 — Basic playable game (v0.8.0)

## Objective

The earlier stages produced the rules engine, reusable boards, and a fleet
deployment editor. Stage 8 connects these to a complete human-versus-computer
game. We deliberately implement the simplest computer policy first, rather
than introducing sophisticated tactics before the game loop is verified.

## 1. Separation of responsibilities

| Layer | Files | Responsibility |
|---|---|---|
| Domain | src/core/gameengine.*, board.*, ship.* | Rules, authoritative boards, turns, shot history, victory and reset. |
| Strategy | src/ai/computerstrategy.h, randomstrategy.* | Choose the next legal target from public opponent observations. |
| Controller | src/gui/mainwindow.* | Coordinate user input, submit shots, schedule computer actions, refresh views. |
| View | src/gui/boardwidget.* | Paint detached snapshots and emit coordinate events. |

Each layer has a single primary purpose. The rules are not duplicated in the
widgets or in the strategy. The original production domain source files are
identical to Stage 7.

## 2. Strategy interface and information hiding

ComputerStrategy declares a virtual selectTarget operation. RandomStrategy
implements it. Its inputs are a const TargetingView reference and the caller's
random-number generator; its result is an optional coordinate. The interface
does not receive a Board, a GameEngine, or an opponent's private fleet layout.
A future strategy can implement that same interface without changing the rules.

TargetingView deliberately cannot distinguish unshot water from a hidden
ship. Both are Unknown. A Miss, Hit or Sunk square has already been targeted.

## 3. Sampling without replacement

RandomStrategy traverses the 100 public cells and collects only Unknown
coordinates in a fixed-capacity array. If the count is zero it returns
std::nullopt. Otherwise std::uniform_int_distribution selects an index in
the populated prefix. Every eligible square is equally probable. On the
next turn the engine supplies an updated view, so the previous square is
absent from the candidates.

The algorithm has O(R x C) time and O(R x C) bounded temporary storage, with
R = C = 10. Unlike repeatedly drawing random row and column values, it cannot
get stuck trying to find a remaining square. The Easy policy does not pursue
nearby hits. The separate placement and target generators avoid coupling
computer actions to the human's use of Auto-place.

## 4. Signals and the event loop

1. Enemy BoardWidget emits cellClicked(row, column).
2. MainWindow calls GameEngine::fire(Human, coordinate).
3. Rejection changes neither board, turn nor shot history. An accepted shot
   updates both snapshots, counts, status and the chronological log.
4. If the phase is still Battle with Computer as currentTurn, start a single-shot
   QTimer (default interval 350 ms). Qt returns to its event loop, so the
   window remains responsive; no blocking sleep is used in the application.
5. The timer emits timeout. Check phase, turn, resetting and closing flags,
   then obtain the sanitized computer targeting view and select a target.
6. Submit the computer shot through the same fire path. If no winner, return
   control to the human. If either shot wins, terminate immediately.

The GameEngine, not the timer or interface, is the authority on turn
alternation. The computer does not fire again after hitting a ship.

## 5. Modal dialogs and lifecycle

QMessageBox has a nested Qt event loop. A pending timer could otherwise fire
while the player decides whether to discard the game. Stop it before opening
the New Game confirmation and set a reset guard. If No is selected, schedule
a new single response only if the computer still has the turn. If Yes,
reset the engine, log, UI interactions and fleet selection. Game over and
window closure also stop the timer.

The 350 ms interval is an interface decision, not a combat rule. A seeded
constructor and zero-delay variant enable reproducible tests without
introducing a debug menu or a cheating mechanism in normal gameplay.

## 6. User interface and information visibility

The deployment panel is replaced by the combat panel only once both fleets
are confirmed. A read-only log displays accepted moves and sunk-ship identity.
Remaining enemy ship count is derived from confirmed sunk reports, not
undisclosed opponent hulls. At game over the engine explicitly authorizes the
full reveal and both boards display surviving ship hulls and shot marks.
The owner board cannot act as a firing input.

## 7. Testing approach

The existing headless regression suite verifies placement and combat rules
independently of Qt. The Stage 8 strategy tests exhaust all 100 possible last
choices, use 128 complete permutations and drive 64 seeded full games.
The GUI tests send genuine Qt mouse events, compare visible states against
a test-owned reference, verify both winner outcomes and simulate modal
restart cancellation and acceptance. A repeat or out-of-turn click cannot
append a log entry or schedule another response.

Run the Stage 8 suites using:

```sh
ctest --test-dir build-debug -R '^stage08_combat_' --output-on-failure
```

## 8. Suggested exercises

- Read RandomStrategy::selectTarget and explain why no repeated shot can occur.
- Trace one miss and one hit from the widget signal through GameEngine and back.
- Explain why a timer must be stopped before a nested modal dialog.
- Play a real game manually on the target Windows or Linux desktop.
- Review what happens if the very last remaining ship is sunk on the human turn.

Next increments may introduce a smarter strategy and other planned functions.
No difficulty selector or persistence is introduced in this stage.
