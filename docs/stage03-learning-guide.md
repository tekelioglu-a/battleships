# Stage 3 — Board and ship representation

Version 0.3.0 | Core-only development increment

## 1. Purpose and architecture

The application needs a correct representation of the game's data before a
graphical board or a computer opponent can exist. Stage 3 establishes this
representation as an independent standard C++17 library. The same code can
be linked by the Windows and Linux builds and tested without Qt.

The original Stage 2 project structure is retained. The Game and Help
menus, central placeholder and event handling have not been redesigned.
Only the numerical Help values and stage/version labels were updated.

```text
       Qt 6 desktop application
                  |
                  v
          battleships_core
                  |
     +------------+------------+
     |            |            |
   Board ------> Ship ------> Coordinate
     |            |
     +------------+-----------> types.h
                  ^
                  |
        headless regression tests
```

The GameEngine (Stage 4) will own the battle state and invoke the board model.
A graphical BoardWidget (Stage 6) will render an appropriate view. A restricted
targeting view is required before computer strategies are introduced. The
current Board::cellStates() is the full owner's placement view, not an enemy
view; neither the UI nor the future AI should expose hidden enemy occupancy.

## 2. Fundamental data types

`src/core/coordinate.h` defines the dimensions and Coordinate. Rows and
columns are signed integers so negative input is recognized rather than
silently converted to a large unsigned array index. This is a value structure,
not an object containing other game state.

| Player-facing position | Internal coordinate |
|---|---|
| A1 | {0, 0} |
| A10 | {0, 9} |
| B1 | {1, 0} |
| J10 | {9, 9} |
| A0 or K1 | Invalid |

The display conversion from letter/number labels is a GUI concern and will
be implemented in Stage 6. The current core accepts integer pairs and
checks their validity with Coordinate::isValid().

`src/core/types.h` contains strongly typed enum classes:

- **ShipType** distinguishes the five fleet identities. Cruiser and Submarine
  are distinct despite both having length three.
- **Orientation** has Horizontal (rightward) and Vertical (downward).
- **CellState** has Water and Ship for deployment. Hit, Miss and Sunk are
  combat states deliberately deferred to Stage 4.
- **PlacementResult** reports Success, InvalidShipType, InvalidOrientation,
  AlreadyPlaced, OutOfBounds or Overlap.

A single constexpr array, kFleetDefinitions, provides each identity, length
and name. The fleet count and total occupied squares are derived from
this table, not maintained as independent game-state counters.

## 3. Ship — encapsulation and valid construction

`ship.h` declares the class interface; `ship.cpp` implements its behaviour.

A Ship stores three private values: type, origin and orientation. Ship length
is read from the fleet metadata, and the actual coordinates are calculated
from the segment index. This avoids storing a second potentially inconsistent
description of its geometry.

Example: the battleship at {2, 4} horizontally occupies {2,4}, {2,5},
{2,6} and {2,7}.

`Ship::create` is a static factory. It returns std::optional<Ship> instead of
constructing a bad object or throwing for ordinary invalid placement input.
The constructor is private, and there are no setters that can make an
already legal ship extend past a boundary.

A negative or enormous coordinate is rejected before any addition or
array indexing. Then origin-to-edge remaining space is compared with the
ship length. Every occupied coordinate is therefore in bounds.

`Ship::coordinateAt(segment)` returns std::nullopt for an invalid segment
rather than allowing an out-of-range access. `occupies(coordinate)` checks
membership through the same coordinate calculation.

## 4. Board — arrays, ownership and single-source state

`board.h` declares the Board interface; `board.cpp` enforces placement.

A Board owns a fixed array of five std::optional<Ship> objects:

```text
Slot 0: Aircraft carrier -> optional<Ship>
Slot 1: Battleship       -> optional<Ship>
Slot 2: Cruiser          -> optional<Ship>
Slot 3: Submarine        -> optional<Ship>
Slot 4: Destroyer        -> optional<Ship>
```

A disengaged optional means the corresponding ship has not been placed.
A populated slot owns exactly one validated ship of that type.

The 10 × 10 board is a logical view of these five stored objects.
`Board::cellStates()` generates a fixed std::array<std::array<CellState, 10>, 10>
snapshot, indexed by [row][column]. It is returned by value; changing its
contents cannot modify the original board. Storage of a second mutable
occupancy array has been avoided intentionally. At most five short ships
need examining, which is appropriate at this scale. Actual performance
can be measured later before considering optimisation.

Deployment and validation use one private function, evaluatePlacement.
It returns the validated candidate and fleet slot, so the checked preview
and actual insertion follow exactly the same rules.

Validation order:
1. Recognized ship type.
2. Recognized orientation.
3. That fleet identity is not already present.
4. The ship geometry fits within the board.
5. No occupied square intersects another ship.

Touching (including side-to-side, end-to-end and diagonal contact) is
permitted because the proposed SRS explicitly allows it. Only overlap is
rejected. No partial mutation occurs because the slot is written only
after every validation succeeds.

## 5. Public API reference

| Method | Purpose |
|---|---|
| Coordinate::isValid() | Check row and column bounds. |
| shipLength(type) | Get a length from the shared definition; invalid type returns 0. |
| Ship::create(type, origin, direction) | Construct validated geometry or return no ship. |
| Ship::coordinateAt(index) | Obtain the coordinate for one valid segment. |
| Ship::occupies(coordinate) | Test membership of a coordinate. |
| Board::canPlaceShip(type, origin, direction) | Validate without changing state. |
| Board::placeShip(type, origin, direction) | Validate and place if legal; return exact result. |
| Board::cellState(coordinate) | Water or Ship; nullopt for invalid coordinates. |
| Board::shipAt(coordinate) | Read-only, non-owning pointer or nullptr. |
| Board::shipOfType(type) | Read-only, non-owning pointer or nullptr. |
| Board::cellStates() | Obtain a value copy of the complete occupancy grid. |
| Board::deployedShipCount() | Count occupied ship slots. |
| Board::occupiedSquareCount() | Sum lengths of placed ships. |
| Board::isFleetComplete() | True when all five distinct ships are deployed. |
| Board::clear() | Remove all ship values and reset derived views. |

A borrowed const Ship pointer is not ownership: do not retain it across
clear(), board assignment or board destruction. A whole Board can be copied
and the copy subsequently modified independently. This is useful for future
placement simulations, and is tested.

## 6. Worked example (standard C++)

This example shows how a caller may exercise the new library without Qt.
It is a complete demonstration program if saved separately and linked to
ship.cpp and board.cpp. It is not an extra production executable, and
the delivered regression test suite already exercises these functions.

```cpp
#include "board.h"
#include <iostream>

int main()
{
    using namespace battleships;
    Board board;

    const auto result = board.placeShip(
        ShipType::AircraftCarrier, {1, 1}, Orientation::Horizontal);

    if (result != PlacementResult::Success)
        return 1;

    const auto duplicate = board.placeShip(
        ShipType::AircraftCarrier, {2, 1}, Orientation::Horizontal);

    const auto overlap = board.placeShip(
        ShipType::Destroyer, {1, 4}, Orientation::Vertical);

    const auto outside = board.placeShip(
        ShipType::Destroyer, {9, 9}, Orientation::Horizontal);

    std::cout << "Occupied: " << board.occupiedSquareCount() << '\n';
    std::cout << "Duplicate rejected: "
              << (duplicate == PlacementResult::AlreadyPlaced) << '\n';
    std::cout << "Overlap rejected: "
              << (overlap == PlacementResult::Overlap) << '\n';
    std::cout << "Out of bounds rejected: "
              << (outside == PlacementResult::OutOfBounds) << '\n';
    return 0;
}
```

The only successful placement is the carrier from B2 through B6. The three
rejections do not consume slots or occupy squares. Expected occupied count:
5. All three rejection flags should be true (printed as 1).

## 7. Testing without the GUI

The regression test executable is deliberately independent of Qt. It
performs a series of checks that remain enabled even if NDEBUG is defined:
an important distinction from using ordinary assert() calls alone. The suite
exhausts coordinate and shape combinations, checks independent expected
geometry, tests overlapping candidates on copied boards, and validates
complete-fleet counts, touching ships, reset and preservation of state.

```text
Stage 3 core: 94867 checks, 0 failures
```

These are 94,867 individual assertions across five test groups, not 94,867
independent executable test cases. See the verification document for the
configurations actually executed. CMake registers stage03_core with CTest
while preserving the Stage 2 smoke test when building the Qt application.

## 8. Scope boundary

Stage 3 does not implement attacks, damage, sinking, game turns, victory,
random full-fleet deployment, positioning controls, difficulty modes or
graphics. Stage 4 introduces the game rules and combat state. The existing
GUI New Game action remains disabled until the appropriate playable stage.
