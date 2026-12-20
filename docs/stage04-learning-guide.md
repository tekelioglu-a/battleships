# Stage 4 — Game rules and separating logic from the GUI

Version 0.4.0 | Standard C++17 headless rules engine

## 1. Why a game engine?

The previous stage implemented a valid single-board model with five private
ship slots. This stage owns two such boards in a new GameEngine class. It
controls who may act and when. The graphical interface will later submit
intentions (place a ship, start, fire at a coordinate) and display results,
instead of implementing rules of its own.

```text
Qt MainWindow / future BoardWidget         Headless test executable
                  |                                |
                  +-------------+------------------+
                                |
                                v
                         GameEngine
                         |        |
                    human Board   computer Board
                         |        |
                   Ship geometry + shot marks
                                |
                           types.h
```

Neither the game engine nor its Board/Ship dependencies include Qt or
platform-specific code. The current Qt window remains unchanged in its
functional structure. The New Game action stays disabled until the
appropriate setup/playing stages.

## 2. Canonical state and derived cell states

The Board continues to own up to five immutable, legally positioned ships
in its fixed-size array. Stage 4 introduces a 10 × 10 boolean array of
accepted incoming shots. A true mark means a valid shot has already been
fired at that square. It does NOT encode what was hit.

Combining the two independent sources produces exactly five owner-facing
states, with no second mutable damage or occupancy matrix.

| Shot mark | Geometry | Derived CellState |
|---|---|---|
| false | water | Water |
| false | ship | Ship |
| true | water | Miss |
| true | ship with unhit segment(s) | Hit |
| true | all segments of this ship targeted | Sunk |

Consequently all earlier hit squares of a ship become Sunk automatically
when its final segment is hit. We do not iterate over neighboring cells
to infer water. Touching fleets are allowed and need to remain independent.

The Board's original occupiedSquareCount() counts geometric occupancy,
including sunk ships. remainingShipCount() instead counts deployed ships
which have at least one unhit segment; allShipsSunk() requires the complete
five-ship fleet and zero surviving ships. An empty board is never a victory.

## 3. The state machine

```text
                        reset()
                          |
                          v
                      Deployment
                          |
                   both fleets complete
                     startBattle()
                          |
                          v
              +------ Human turn <-----+
              |                        |
          valid shot               valid shot
              |                        |
           victory? --- no ---> Computer turn
              |                        |
             yes                   victory?
              |                        |
              +------> Finished <--- yes
```

The arrow from a valid computer shot to Human turn applies when that shot
does not win. Every non-winning accepted shot, even a hit or sinking, passes
the turn. Invalid, repeated and out-of-turn shots do not pass it.

StartBattle requires two complete legal fleets. Deployment and clearFleet
are closed during and after combat. reset() explicitly abandons the current
game and clears both fleets, shots, accepted history, winner and turn.
A graphical confirmation dialogue belongs to a later GUI stage.

## 4. One shot as a transaction

```cpp
ShotReport report = game.fire(PlayerSide::Human, {0, 0});
```

GameEngine first checks the submitted side, active battle and current turn.
The defender is always the opposite board. Board::receiveShot() then
validates the coordinate, complete fleet, non-destroyed state and prior mark.

If the shot is rejected, neither the board nor the engine changes state.
For an accepted shot, exactly one square is marked, and the outcome is
calculated. Miss, Hit and Sunk are the accepted outcomes.

GameEngine records the sanitized result in a fixed chronological array.
At most 200 distinct shot marks can exist across two 100-square boards,
and a legal battle actually ends by shot 199. Therefore the history has a
fixed capacity of 200 records, with no dynamic allocation on a shot.

Finally the engine checks whether the defender's complete fleet has sunk.
If so, it records the winner and finishes immediately; otherwise it
alternates the turn. There is no automatic extra shot for a hit and no
post-victory retaliation.

## 5. Encapsulation, protected information and history

Board has full owner-facing geometry. It is not an appropriate input
to a targeting algorithm, which must not cheat.

TargetingView is a detached value with its own restricted cell enum.

| Owner-facing state | Attacker-facing state |
|---|---|
| Water | Unknown |
| Ship | Unknown |
| Miss | Miss |
| Hit | Hit |
| Sunk | Sunk |

The view also contains only the geometry of confirmed sunk ships. Ordinary
hits have no ShipType or Ship value in their result or history record.
A sunk event copies the fully discovered ship (identity, length, origin,
orientation and occupied coordinates via Ship::coordinateAt).

GameEngine::boardForOwner(side) is a read-only full Board pointer for the
trusted application controller; it is not an access-control boundary.
A future AI must be passed the detached GameEngine::targetingView(attacker)
result, not the engine itself or an enemy Board. The finalReveal(side)
method explicitly supplies the full grid only after the Finished phase,
separately from the restricted view, which continues to represent known
shot observations.

## 6. Public API reference

| Method | Effect or result |
|---|---|
| Board::receiveShot(coordinate) | Apply valid incoming shot on a complete, surviving fleet. |
| Board::wasTargeted(coordinate) | Check whether a valid square was fired at. |
| Board::shotCount() | Count accepted incoming shots derived from marks. |
| Board::isShipSunk(type) | Derive sinking from complete segment coverage. |
| Board::remainingShipCount() | Count placed ships not sunk. |
| Board::allShipsSunk() | Complete standard fleet fully destroyed. |
| Board::targetingView() | Detached masked observations for an attacker. |
| GameEngine::phase() | Deployment, Battle or Finished. |
| GameEngine::currentTurn() | Optional side; no active turn outside Battle. |
| GameEngine::winner() | Optional winning side after victory. |
| GameEngine::canPlaceShip(side, type, origin, orientation) | Read-only setup check. |
| GameEngine::placeShip(side, type, origin, orientation) | Add one legal ship during setup only. |
| GameEngine::clearFleet(side) | Clear that deployment before start. |
| GameEngine::startBattle() | Check both fleets; human starts on success. |
| GameEngine::fire(side, coordinate) | Validate and apply a single shot at the other board. |
| GameEngine::boardForOwner(side) | Trusted, read-only owner board. |
| GameEngine::targetingView(attacker) | Attack observations only, no hidden enemy coordinates. |
| GameEngine::finalReveal(side) | Full grid only after Finished. |
| GameEngine::shotCount() | Accepted global history length. |
| GameEngine::historyAt(index) | Optional copy of the accepted shot record. |
| GameEngine::reset() | Return to empty deployment phase. |

ShotReport::accepted() checks whether an outcome consumes a turn.
ShotReport::sunkShip contains the ship ONLY when the outcome is Sunk.
All game and board query results for invalid sides/coordinates are rejected
or empty according to their documented return types.

## 7. Complete headless worked example

The following standalone demonstration uses scripted (not intelligent)
moves. It places the same legal fixture on both sides for simplicity and
fires one valid human hit, one valid computer miss, then attempts a repeat
shot by the human. This example can be compiled alongside ship.cpp,
board.cpp and gameengine.cpp without Qt.

```cpp
#include "gameengine.h"
#include <iostream>

int main()
{
    using namespace battleships;
    GameEngine game;

    for (const auto side : {PlayerSide::Human, PlayerSide::Computer}) {
        if (game.placeShip(side, ShipType::AircraftCarrier, {0, 0},
                           Orientation::Horizontal) != PlacementResult::Success ||
            game.placeShip(side, ShipType::Battleship, {0, 5},
                           Orientation::Horizontal) != PlacementResult::Success ||
            game.placeShip(side, ShipType::Cruiser, {1, 0},
                           Orientation::Horizontal) != PlacementResult::Success ||
            game.placeShip(side, ShipType::Submarine, {2, 0},
                           Orientation::Vertical) != PlacementResult::Success ||
            game.placeShip(side, ShipType::Destroyer, {8, 9},
                           Orientation::Vertical) != PlacementResult::Success)
            return 1;
    }

    if (game.startBattle() != StartResult::Started)
        return 1;

    const auto hit = game.fire(PlayerSide::Human, {0, 0});
    const auto miss = game.fire(PlayerSide::Computer, {4, 4});
    const auto repeated = game.fire(PlayerSide::Human, {0, 0});

    std::cout << "Human hit: " << (hit.outcome == ShotOutcome::Hit) << '\n';
    std::cout << "Computer miss: " << (miss.outcome == ShotOutcome::Miss) << '\n';
    std::cout << "Repeat rejected: "
              << (repeated.outcome == ShotOutcome::AlreadyTargeted) << '\n';
    std::cout << "Accepted moves: " << game.shotCount() << '\n';
    std::cout << "Still human turn: "
              << (game.currentTurn() == PlayerSide::Human) << '\n';

    return hit.outcome == ShotOutcome::Hit &&
           miss.outcome == ShotOutcome::Miss &&
           repeated.outcome == ShotOutcome::AlreadyTargeted &&
           game.shotCount() == 2 &&
           game.currentTurn() == PlayerSide::Human ? 0 : 1;
}
```

Expected output:

```text
Human hit: 1
Computer miss: 1
Repeat rejected: 1
Accepted moves: 2
Still human turn: 1
```

The two accepted shots are the only moves added to history. The repeated
shot does not damage the carrier again and the human remains entitled to
fire at another square.

## 8. Verification and next stage

The Stage 3 placement suite is unchanged. Stage 4 adds six rule test groups
and 64 fixed-seed fixture simulations. Every simulation uses an independent
fixture oracle to predict shot outcomes and victory. These are tests, not
a computer opponent or a benchmark of difficulty levels.

Stage 5 focuses on formalizing, extending and automating the complete
regression suite. No automatic deployment, computer strategy, graphical
board, interactive setup, timers, persistence or animation is introduced here.
