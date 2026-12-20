cmake_minimum_required(VERSION 3.16)

project(battleships VERSION 0.13.0 LANGUAGES CXX)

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
    src/core/fleetdeployment.h
    src/core/fleetdeployment.cpp
)
target_include_directories(battleships_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
)

# The AI layer depends only on the public core observation/coordinate types,
# not on any GUI or platform implementation. Headless tests use the same code.
add_library(battleships_ai STATIC
    src/ai/computerstrategy.h
    src/ai/randomstrategy.h
    src/ai/randomstrategy.cpp
    src/ai/targetselection.h
    src/ai/targetselection.cpp
    src/ai/hunttargetstrategy.h
    src/ai/hunttargetstrategy.cpp
    src/ai/placementstrategy.h
    src/ai/placementstrategy.cpp
    src/ai/difficulty.h
    src/ai/difficulty.cpp
)
target_include_directories(battleships_ai PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ai"
)
target_link_libraries(battleships_ai PUBLIC battleships_core)

# Benchmark the exact production strategies without Qt or testing dependencies.
add_executable(battleships_ai_benchmark benchmarks/ai_benchmark.cpp)
target_link_libraries(battleships_ai_benchmark PRIVATE battleships_ai)

# Keep the original Qt desktop application enabled by default. Turning it
# off creates a genuinely headless build with no Qt discovery or dependency.
option(BATTLESHIPS_BUILD_GUI "Build the Qt 6 Widgets desktop application" ON)

if(BATTLESHIPS_BUILD_GUI)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Multimedia)

    # Serialization and preferences use Qt Core, not Widgets or GUI internals.
    add_library(battleships_persistence STATIC
        src/persistence/preferences.h src/persistence/preferences.cpp
        src/persistence/jsonfile.h src/persistence/jsonfile.cpp
        src/persistence/sessionstore.h src/persistence/sessionstore.cpp
        src/persistence/history.h src/persistence/history.cpp
    )
    target_include_directories(battleships_persistence PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src/persistence")
    target_link_libraries(battleships_persistence PUBLIC Qt6::Core battleships_core battleships_ai)

    # Compile the reusable Widgets layer once, shared by the application and
    # automated graphical tests. The core library still has no Qt dependency.
    add_library(battleships_widgets STATIC
        src/gui/boardwidget.h
        src/gui/boardwidget.cpp
        src/gui/mainwindow.h
        src/gui/mainwindow.cpp
        src/gui/heatmapdialog.h
        src/gui/heatmapdialog.cpp
        src/gui/historydialog.h
        src/gui/historydialog.cpp
        src/gui/localization.h
        src/gui/localization.cpp
        src/gui/visualassets.h src/gui/visualassets.cpp
        src/gui/windowfit.h src/gui/windowfit.cpp
        src/gui/visualeffects.h src/gui/visualeffects.cpp
        src/gui/fleetstrip.h src/gui/fleetstrip.cpp
        src/gui/soundmanager.h src/gui/soundmanager.cpp
        src/gui/audiovisualdialog.h src/gui/audiovisualdialog.cpp
        resources/audiovisual.qrc
        translations/battleships_translations.qrc
    )
    set_target_properties(battleships_widgets PROPERTIES AUTOMOC ON AUTORCC ON)
    target_include_directories(battleships_widgets PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/src/gui"
    )
    target_link_libraries(battleships_widgets PUBLIC Qt6::Widgets Qt6::Multimedia battleships_core battleships_ai battleships_persistence)

    qt_add_executable(battleships src/main.cpp)
    # Suppress the separate console window on Windows, as in Stage 2.
    set_target_properties(battleships PROPERTIES WIN32_EXECUTABLE TRUE)
    target_link_libraries(battleships PRIVATE battleships_widgets)

    # Preserve UTF-8 literals when compiling with Microsoft's compiler.
    if(MSVC)
        target_compile_options(battleships_widgets PRIVATE /utf-8)
        target_compile_options(battleships_persistence PRIVATE /utf-8)
        target_compile_options(battleships PRIVATE /utf-8)
    endif()
    target_compile_definitions(battleships PRIVATE
        BATTLESHIPS_VERSION="${PROJECT_VERSION}"
    )
endif()

# One shared headless regression runner contains all seven engine/AI suites.
# Keep the earlier CTest names so targeted regression runs remain available.
include(CTest)
if(BUILD_TESTING)
    add_test(NAME stage11_benchmark_smoke COMMAND battleships_ai_benchmark --pairs 8 --solo 8)
    set_tests_properties(stage11_benchmark_smoke PROPERTIES TIMEOUT 45)
    add_executable(battleships_regression_tests
        tests/test_support.h
        tests/test_support.cpp
        tests/test_fixtures.h
        tests/test_fixtures.cpp
        tests/regression_main.cpp
        tests/stage03_core_tests.cpp
        tests/stage04_rules_tests.cpp
        tests/stage05_exhaustive_tests.cpp
        tests/stage07_deployment_core_tests.cpp
        tests/stage08_combat_core_tests.cpp
        tests/stage09_ai_tests.cpp
        tests/stage10_probability_tests.cpp
    )
    target_link_libraries(battleships_regression_tests PRIVATE battleships_core battleships_ai)

    add_test(NAME stage03_core COMMAND battleships_regression_tests --suite stage03)
    add_test(NAME stage04_rules COMMAND battleships_regression_tests --suite stage04)
    add_test(NAME stage05_exhaustive COMMAND battleships_regression_tests --suite stage05)
    add_test(NAME stage07_deployment_core COMMAND battleships_regression_tests --suite stage07)
    add_test(NAME stage08_combat_core COMMAND battleships_regression_tests --suite stage08)
    add_test(NAME stage09_ai COMMAND battleships_regression_tests --suite stage09)
    add_test(NAME stage10_probability COMMAND battleships_regression_tests --suite stage10)
    # More headroom for exhaustive Debug runs on slower target machines.
    set_tests_properties(stage03_core stage04_rules PROPERTIES TIMEOUT 60)
    set_tests_properties(stage05_exhaustive stage07_deployment_core stage08_combat_core stage09_ai stage10_probability PROPERTIES TIMEOUT 240)

    if(BATTLESHIPS_BUILD_GUI)
        # Use the same production widget library for automated GUI regression.
        add_executable(battleships_board_tests
            tests/stage06_board_tests.cpp
            tests/gui_test_support.h
            tests/test_support.cpp
            tests/test_fixtures.cpp
        )
        target_link_libraries(battleships_board_tests PRIVATE battleships_widgets)
        if(MSVC)
            target_compile_options(battleships_board_tests PRIVATE /utf-8)
        endif()
        add_test(NAME stage06_boards COMMAND battleships_board_tests)
        set_tests_properties(stage06_boards PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            TIMEOUT 30
        )

        # Stage 7 exercises the live placement controls in the real widget layer.
        add_executable(battleships_deployment_tests
            tests/stage07_deployment_gui_tests.cpp
            tests/test_support.cpp
            tests/gui_test_support.h
        )
        target_link_libraries(battleships_deployment_tests PRIVATE battleships_widgets)
        if(MSVC)
            target_compile_options(battleships_deployment_tests PRIVATE /utf-8)
        endif()
        add_test(NAME stage07_deployment_gui COMMAND battleships_deployment_tests)
        set_tests_properties(stage07_deployment_gui PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            TIMEOUT 45
        )

        # Exercise the actual GUI's human/computer turns and game lifecycle.
        add_executable(battleships_combat_tests
            tests/stage08_combat_gui_tests.cpp
            tests/test_support.cpp
            tests/test_fixtures.cpp
            tests/gui_test_support.h
        )
        target_link_libraries(battleships_combat_tests PRIVATE battleships_widgets)
        if(MSVC)
            target_compile_options(battleships_combat_tests PRIVATE /utf-8)
        endif()
        add_test(NAME stage08_combat_gui COMMAND battleships_combat_tests --suite stage08)
        add_test(NAME stage09_difficulty_gui COMMAND battleships_combat_tests --suite stage09)
        set_tests_properties(stage08_combat_gui stage09_difficulty_gui PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            TIMEOUT 60
        )

        # Exercise the actual modeless inspector and public pre-shot snapshots.
        add_executable(battleships_heatmap_tests
            tests/stage10_heatmap_gui_tests.cpp
            tests/test_support.cpp
            tests/test_fixtures.cpp
            tests/gui_test_support.h
        )
        target_link_libraries(battleships_heatmap_tests PRIVATE battleships_widgets)
        if(MSVC)
            target_compile_options(battleships_heatmap_tests PRIVATE /utf-8)
        endif()
        add_test(NAME stage10_heatmap_gui COMMAND battleships_heatmap_tests)
        set_tests_properties(stage10_heatmap_gui PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60
        )

        # Verify both embedded catalogs, persistent preferences and live translation.
        add_executable(battleships_i18n_tests
            tests/stage10a_i18n_gui_tests.cpp
            tests/test_support.cpp
            tests/gui_test_support.h
        )
        target_link_libraries(battleships_i18n_tests PRIVATE battleships_widgets)
        if(MSVC)
            target_compile_options(battleships_i18n_tests PRIVATE /utf-8)
        endif()
        add_test(NAME stage10a_i18n_gui COMMAND battleships_i18n_tests)
        set_tests_properties(stage10a_i18n_gui PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30
        )

        # Session storage, corruption rejection, history and actual GUI lifecycle.
        add_executable(battleships_management_tests
            tests/stage11_management_tests.cpp tests/test_support.cpp tests/gui_test_support.h)
        target_link_libraries(battleships_management_tests PRIVATE battleships_widgets)
        if(MSVC)
            target_compile_options(battleships_management_tests PRIVATE /utf-8)
        endif()
        add_test(NAME stage11_management COMMAND battleships_management_tests)
        set_tests_properties(stage11_management PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 45)

        # Stage 12 uses embedded artwork, actual Qt Multimedia cue routing and GUI preferences.
        add_executable(battleships_audiovisual_tests
            tests/stage12_audiovisual_tests.cpp tests/test_support.cpp tests/gui_test_support.h)
        target_link_libraries(battleships_audiovisual_tests PRIVATE battleships_widgets)
        if(MSVC)
            target_compile_options(battleships_audiovisual_tests PRIVATE /utf-8)
        endif()
        add_test(NAME stage12_audiovisual COMMAND battleships_audiovisual_tests)
        set_tests_properties(stage12_audiovisual PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 45)

        # Verify compact layout and the real bilingual About dialog.
        add_executable(battleships_layout_tests
            tests/stage12a_layout_tests.cpp tests/test_support.cpp tests/gui_test_support.h)
        target_link_libraries(battleships_layout_tests PRIVATE battleships_widgets)
        target_compile_definitions(battleships_layout_tests PRIVATE BATTLESHIPS_VERSION="${PROJECT_VERSION}")
        if(MSVC)
            target_compile_options(battleships_layout_tests PRIVATE /utf-8)
        endif()
        add_test(NAME stage12a_layout COMMAND battleships_layout_tests)
        set_tests_properties(stage12a_layout PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)

        add_test(NAME stage02_smoke COMMAND battleships --smoke-test)
        set_tests_properties(stage02_smoke PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            TIMEOUT 15
        )
    endif()
endif()

# Distribution is an opt-in extension of the GUI build. Headless builds and
# normal developer builds never need installer tools or a newer Qt SDK.
option(BATTLESHIPS_ENABLE_PACKAGING "Enable native distribution packages" OFF)
if(BATTLESHIPS_BUILD_GUI AND BATTLESHIPS_ENABLE_PACKAGING)
    include(cmake/Distribution.cmake)
endif()
