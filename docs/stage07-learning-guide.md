# Stage 7 — Human fleet deployment interface

Version 0.7.0 | Learning guide

## 1. Try the new interface

1. Select one of the five distinct ships in the Ship dropdown. Each item shows
   its length and whether it is already placed.
2. Hover over the left board. Its proposed first square is the pointer cell.
   The hull extends right for Horizontal or down for Vertical. A green overlay
   with a + means valid; a red overlay with ! means invalid, with the exact
   reason in the status bar. At an edge, only the in-board portion is painted.
3. Press Rotate or R to change the proposed orientation. Nothing is committed
   until you left-click a valid starting square.
4. After placing a new ship, the next available identity is selected. To move
   an already placed ship, select its Placed entry and choose another position.
   Remove ship returns the selected identity to the undeployed list.
5. Auto-place fleet replaces the entire current fleet with a legal random
   arrangement; Clear fleet deliberately removes all current human placements.
6. Start Battle is enabled only once all five ships are placed. Clicking it
   confirms your fleet, automatically deploys the hidden computer fleet and
   starts the real rules engine. Fleet editing is then disabled. Interactive
   firing is the next development stage.
7. Game > New Game starts over. Confirm discarding an existing fleet or cancel.

## 2. Why the architecture matters

The Stage 6 window used a temporary sample GameEngine and discarded it after
drawing the boards. Stage 7 creates a persistent GameEngine member in MainWindow.
BoardWidget remains a read-only snapshot painter and emits coordinate signals.
The controller owns proposal orientation/selection, but fleet occupancy,
identity, validity and phase are derived exclusively from the engine.

| Component | Responsibility |
|---|---|
| Board | Canonical immutable ship geometry, shot marks, strict placement and removal. |
| GameEngine | Deployment phase, validated place-or-move transaction, removal, auto-installation and start gate. |
| fleetdeployment.cpp | Generate complete randomized geometry with the original Board validator. |
| MainWindow | Selection controls, orientation, status, snapshot refresh and confirmation. |
| BoardWidget | Draw safe owner/target snapshots and transient proposal overlay. |

## 3. Transactional placement and repositioning

The original placeShip API still rejects duplicate identities. Moving a ship
requires a separate edit operation: if a ship is placed, a move can reuse its
former squares while still rejecting collisions with other ships.

GameEngine::preparePlacementEdit constructs a copy of the existing Board,
removes the old instance of the selected identity from that copy, and calls
the existing Board::placeShip method. Both preview and commit call this helper.

```text
original board -> temporary copy -> remove same identity if present
               -> existing placement validator
               -> success? commit the copy : keep original unchanged
```

This is a simple transaction. Even if an attempted move is out of bounds or
overlapping, it cannot destroy the previously correct placement.

Board::removeShip rejects removal after receiving fire; GameEngine also rejects
every edit after leaving Deployment. The phase check remains in the rules layer
even though the GUI disables the corresponding controls.

## 4. Preview versus commit

Mouse movement emits cellHovered(row, column). MainWindow asks
canSetShipPlacement for the result and forwards the selected identity, origin,
orientation and result to BoardWidget::setPlacementPreview.

Painting never changes the engine. The widget uses the shared fleet length
only to draw the visible proposal and the provided result to choose its style.
It clips out-of-bounds positions instead of indexing them. The same geometry
conversion introduced in Stage 6 still maps each mouse point to the grid.

A valid click calls setShipPlacement, which revalidates at the time of the
mutation. The GUI does not trust a cached preview as permission to commit.
After success, the UI redraws from a new owner snapshot.

## 5. Randomized fleet generation and backtracking

Automatic deployment is shared between the human and computer. A random
arrangement is not created by bypassing Board or by directly modifying its
private storage. Instead:

- Start from an empty Board.
- For the next canonical fleet identity enumerate all in-board origins in both
  orientations. Ask Board::canPlaceShip which candidates are legal.
- Shuffle those legal candidates using the caller's seeded mt19937.
- Copy the partial board, place one candidate and recursively try the next ship.
- If no continuation works, try the next candidate (backtracking).
- Return a complete board after all five identities are placed.

The recursion increases by one ship at every step and has a fixed fleet-size
depth. The search tries a finite candidate list rather than using an unbounded
random retry loop. The GameEngine installs a generated board only after all
five identities have been successfully placed. Existing layouts are therefore
not accidentally lost if the generator fails.

A fixed seed is reproducible within the same standard-library implementation.
The shuffle algorithm is not required to be identical across libraries, and
the method does not promise equal probability for every possible complete fleet.

## 6. Phase control and opponent secrecy

A complete player fleet is required to enable Start Battle. When clicked,
MainWindow rechecks that deployment is open and that the fleet is complete.
The computer uses the same automatic generator. GameEngine::startBattle
validates both complete fleets and grants the human the first turn.

The computer's full board is never supplied to the opposing widget. The
widget instead receives GameEngine::targetingView(Human), which displays all
unfired cells as Unknown and does not contain undiscovered ship geometry.

The controller clears preview and selection state and disables all editing
controls on confirmation. This is the point at which Stage 8 can begin
submitting human shots and calling a computer strategy.

## 7. Tests

The core tests check all 2,880 possible repositioning candidates on two fixed
five-ship layouts, including orientations, on-board origins and the one-cell
halo. An independent test fixture predicts success/overlap/out-of-bounds
without using engine placement validation. They also validate automatic fleets
over 256 explicit seeds for both owners, test phase gates and verify removal.

The GUI tests dispatch real Qt mouse events and click actual controls. They
check proposal rendering with QImage, inspect snapshots, fill a fleet manually,
remove and restore a ship, confirm the fleet, test automatic placement, verify
enemy secrecy, and accept or cancel a New Game confirmation.

Read stage07-verification.md for the actual results and limitations.
