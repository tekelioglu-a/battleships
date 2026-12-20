# Stage 2 — Understanding the application

The idea is to establish the build and GUI infrastructure before writing
the game rules. Each source file has a small, well-defined responsibility.

## 1. CMakeLists.txt

CMake is a build-system generator, not a C++ compiler. It takes the
project definition, locates Qt and prepares the chosen native build
system (such as Ninja, Make or MSBuild).

- cmake_minimum_required specifies the project's CMake baseline.
- project names the executable project and defines version 0.2.0.
- CMAKE_CXX_STANDARD selects C++17; the REQUIRED and EXTENSIONS settings
  require the standard language mode.
- CMAKE_AUTOMOC enables Qt's meta-object compiler for Q_OBJECT.
- find_package locates a Qt 6 installation and its Widgets module.
- qt_add_executable lists the target's source files.
- target_link_libraries links the Qt Widgets target and its transitive
  dependencies; manually hard-coding Qt library paths is unnecessary.
- target_compile_definitions makes the project version available to C++.
- WIN32_EXECUTABLE selects the Windows GUI subsystem, leaving Linux
  unaffected.
- include(CTest) and add_test register the executable's smoke-test mode.

During configuration, CMake identifies the compiler and dependencies.
During compilation, the C++ source files become object files. During
linking, the object files and Qt libraries become one application target.

## 2. src/main.cpp — application entry point

```cpp
QApplication app(argc, argv);
MainWindow window;
window.show();
return app.exec();
```

QApplication initializes the graphical application and owns its event
loop. MainWindow is created on the stack. show() makes it visible.
exec() processes events, including mouse clicks, keyboard input, paint
requests and window-close events. It normally returns when the last
window closes. The function then ends and the stack objects are destroyed.

The actual source also assigns the application's name/version and
offers a test-only command-line switch.

## 3. src/gui/mainwindow.h — interface of the class

MainWindow is derived from QMainWindow. It declares its public
constructor and private helpers for menus, rules and About. The
header guard prevents repeated inclusion. Q_OBJECT enables Qt's
meta-object features, including class-specific translation context.

## 4. src/gui/mainwindow.cpp — implementation

The constructor sets the initial window geometry, installs a central
QLabel placeholder, creates the menu bar and shows a status message.
QMainWindow manages its central area, menu bar and status bar.
No explicit custom layout is needed until the boards and controls arrive.

This line creates an actionable menu command:

```cpp
auto *exitAction = gameMenu->addAction(tr("E&xit"));
```

This line connects the action to behaviour:

```cpp
connect(exitAction, &QAction::triggered, this, &QWidget::close);
```

Qt implements communication between objects through signals and slots.
A signal indicates that something happened (the action was selected).
The connected function responds (the window closes). Unlike a polling
loop, the application need not repeatedly ask whether a menu command
has been selected. These typed connections let the compiler check the
function signatures.

The rules and About commands use QMessageBox. The New Game command is
disabled rather than pretending an unimplemented game exists.

Qt parent-child ownership means that the main window takes care of
its child widgets and menus, and the menu owns the actions it creates.
No manual deletion of those child objects is needed. The top-level
MainWindow itself is stack-allocated in main().

User-facing strings use tr() so that translation can be introduced
without embedding user-interface English text in the game rules.

## 5. Testing

The same application can be invoked with --smoke-test. A one-shot Qt
timer schedules a test at the start of the event loop. The test checks
window visibility, central widget, the two registered menus and the
expected action states. It then triggers the actual Exit action and
checks that the window closes. CTest runs it with Qt's offscreen
platform and a time limit.

A smoke test proves that a small set of foundational functions work;
it does not prove that all GUI behaviour is correct. The rules and
About dialogs and normal interactive operation still require the manual
checks in the README. No game-rule tests can run yet because those
rules have not been implemented.

## 6. Git

The repository should track source code, documentation, build definitions,
resources and tests, not compiler-created build outputs or machine-specific
Qt Creator settings. The .gitignore file enforces the proposed policy
for untracked files. An ignore rule does not automatically remove files
that are already tracked.

An existing repository is preserved. This increment is supplied as a
source overlay for the project owner to review and commit; it does not
contain another .git directory.

## 7. Next stage

Stage 3 introduces Coordinate, ShipType, CellState, Ship and Board in
src/core. Keeping those classes independent of Qt Widgets will make
them easier to test without opening a window.
