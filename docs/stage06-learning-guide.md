# Stage 6 — Graphical boards

Version 0.6.0 | Learning guide

## 1. What we have built

Until Stage 5 all rules could be executed without a window. Now the desktop
application displays two boards through the same reusable Qt class. It still
does not offer interactive deployment or a playable match. The screen shows a
clearly labelled example, constructed with genuine placement and shot APIs.

| Existing/new component | Responsibility |
|---|---|
| Board, Ship, GameEngine | Rules and authoritative state, without Qt. |
| BoardWidget | Copy and draw a safe display snapshot; report pointer events. |
| MainWindow | Create two instances, manage their layout and coordinate feedback. |
| battleships_widgets | Compile and share the production GUI classes. |
| battleships_board_tests | Exercise GUI geometry, painting, mouse events and integration. |

## 2. A custom QWidget

QWidget is the base class of Qt Widgets controls. We create a subclass rather
than using one hundred buttons per board:

```cpp
class BoardWidget final : public QWidget
{
    Q_OBJECT
    // Public snapshot update methods, signals and event overrides.
};
```

Q_OBJECT enables Qt meta-object functionality, including custom signals. CMake's
AUTOMOC runs Qt's Meta-Object Compiler to generate the necessary code. We compile
the class once into battleships_widgets, then link the same library into the
window and the graphical test executable.

MainWindow constructs two distinct BoardWidget objects. Their public methods
and drawing algorithm are identical. Qt's parent-child hierarchy owns the
allocated widgets; they are deleted automatically with their parent.

## 3. Model and graphical snapshots

The GUI does not store a pointer to a mutable GameEngine or Board. The owner
instance receives `setOwnerBoard(const Board &)`, which copies cell states and
immutable own ship geometry. The opponent instance receives
`setTargetingView(const TargetingView &)`, which copies only what a player is
allowed to know.

The distinction matters: unknown water and undiscovered opponent ships produce
the same visual state. Only a confirmed sunk ship supplies a visible enemy hull.
Replacing a previously used owner view with a TargetingView also replaces all
stored geometry, rather than simply hiding it. The snapshot remains valid after
the original Board or demo GameEngine is destroyed.

## 4. The paint event and QPainter

Qt calls paintEvent when a widget becomes visible, resizes, or needs a repaint.
The BoardWidget creates a QPainter for the event. It draws, in order:

1. Background, sea squares, and grid lines.
2. Row and column labels.
3. Continuous rounded hulls, using each visible Ship's origin, length and
   direction to find its first and last cell.
4. Shot marks: a ring for a miss, an outlined orange cross for a hit, and white
   crosses on a dark red sunk hull.
5. Selection and hover outlines.

The distinction between hit and miss uses different shapes and not only colour.
The widget calls update() after a change, asking Qt to schedule a repaint;
it does not invoke paintEvent manually.

Qt uses logical pixel coordinates, which supports high-DPI rendering without
application code multiplying every coordinate by a screen scale factor.

## 5. Geometry and conversion

The playable grid uses square cells, centered together with one row and one
column of coordinate labels. The cell side is the integer minimum of the
available width divided by 11 and the available height divided by 11.
One geometry method, gridRect(), is shared by both painting and pointer
coordinate conversion; this prevents mismatched click and drawing locations.

For a pointer at local position (x, y), first subtract the grid origin.
Reject values outside the half-open rectangle (including its right and bottom
edges). Divide valid local offsets by the cell side to obtain zero-based
indices:

```text
column = floor((x - gridLeft) / side)
row    = floor((y - gridTop) / side)
```

For A1, row and column are both zero. For J10, both are nine. No matter the
window size, the GUI forwards zero-based Coordinate values to future controllers.

## 6. Handling events, signals and slots

Qt's event loop dispatches mouseMoveEvent, mousePressEvent and leaveEvent.
setMouseTracking(true) allows movement events even without a button pressed.
BoardWidget maps the event's local point into a cell. A valid left press
selects that square; a click on a label or margin is ignored.

```cpp
emit cellClicked(coordinate.row, coordinate.column);
```

MainWindow listens with a typed signal/slot connection to a lambda:

```cpp
connect(board, &BoardWidget::cellClicked, this,
    [this, board](int row, int column) {
        describeCell(*board, row, column, true);
    });
```

This illustrates how Qt separates an event producer from whoever reacts.
The widget emits a request or notification; the window handles it. At Stage 6
the receiver reports the coordinate and state in the status bar only. Stage 7
can use the same signal for placement, and Stage 8 for firing, while the rules
still reside in GameEngine.

## 7. Testing the new GUI

The Qt tests use QApplication and the same real widget classes as the app.
They use the Stage 5 CHECK/REQUIRE harness, send synthetic Qt mouse events,
resize the widgets and window, and render the actual widget into QImage for
pixel comparisons. Two different undiscovered opponent layouts must yield
identical images, including after switching from a full owner view.

Using the offscreen Qt platform allows Qt painting and events on a build server
with no display. It does not replace manual verification with real Windows and
Linux desktop input, themes and display configurations.

## 8. Try it in Qt Creator

- Run battleships and inspect cells by moving the pointer or clicking.
- Resize to the documented minimum and back.
- Notice that both intact and damaged ships and different marks are visible on
  the left; only discovered shot outcomes and sunk geometry appear on the right.
- Run battleships_board_tests. Then run all the earlier engine regression tests.
- Observe that the Game > New Game action remains disabled and that clicking
  the board cannot actually change a game.

Stage 7 will replace the sample demonstration with real fleet deployment.
