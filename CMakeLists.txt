cmake_minimum_required(VERSION 3.16)

project(battleships VERSION 0.5.0 LANGUAGES CXX)

# Use the same C++ language standard on Windows and Linux.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The model is standard C++ only. It can be compiled and tested even if
# the complete GUI directory and the Qt SDK are absent.
add_library(battleships_core STATIC
    src/core/coordinate.h
    src/core/types.h
    src/core/ship.h
    src/core/ship.cpp
    src/core/board.h
    src/core/board.cpp
    src/core/gameengine.h
    src/core/gameengine.cpp
)
target_include_directories(battleships_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
)

# Keep the original Qt desktop application enabled by default. Turning it
# off creates a genuinely headless build with no Qt discovery or dependency.
option(BATTLESHIPS_BUILD_GUI "Build the Qt 6 Widgets desktop application" ON)

if(BATTLESHIPS_BUILD_GUI)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

    qt_add_executable(battleships
        src/main.cpp
        src/gui/mainwindow.h
        src/gui/mainwindow.cpp
    )

    # Only the GUI has Q_OBJECT classes and requires Qt meta-object generation.
    # Suppress the separate console window on Windows, as in Stage 2.
    set_target_properties(battleships PROPERTIES
        AUTOMOC ON
        WIN32_EXECUTABLE TRUE
    )

    # Both platform builds use the same GUI sources and the same core library.
    target_link_libraries(battleships PRIVATE Qt6::Widgets battleships_core)

    # Preserve UTF-8 literals when compiling with Microsoft's compiler.
    if(MSVC)
        target_compile_options(battleships PRIVATE /utf-8)
    endif()
    target_compile_definitions(battleships PRIVATE
        BATTLESHIPS_VERSION="${PROJECT_VERSION}"
    )
endif()

# One shared headless regression runner contains all three test suites.
# Keep the earlier CTest names so targeted regression runs remain available.
include(CTest)
if(BUILD_TESTING)
    add_executable(battleships_regression_tests
        tests/test_support.h
        tests/test_support.cpp
        tests/test_fixtures.h
        tests/test_fixtures.cpp
        tests/regression_main.cpp
        tests/stage03_core_tests.cpp
        tests/stage04_rules_tests.cpp
        tests/stage05_exhaustive_tests.cpp
    )
    target_link_libraries(battleships_regression_tests PRIVATE battleships_core)

    add_test(NAME stage03_core COMMAND battleships_regression_tests --suite stage03)
    add_test(NAME stage04_rules COMMAND battleships_regression_tests --suite stage04)
    add_test(NAME stage05_exhaustive COMMAND battleships_regression_tests --suite stage05)
    # More headroom for exhaustive Debug runs on slower target machines.
    set_tests_properties(stage03_core stage04_rules PROPERTIES TIMEOUT 60)
    set_tests_properties(stage05_exhaustive PROPERTIES TIMEOUT 240)

    if(BATTLESHIPS_BUILD_GUI)
        add_test(NAME stage02_smoke COMMAND battleships --smoke-test)
        set_tests_properties(stage02_smoke PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            TIMEOUT 15
        )
    endif()
endif()
