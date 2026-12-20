cmake_minimum_required(VERSION 3.16)

project(battleships VERSION 0.2.0 LANGUAGES CXX)

# Use the same C++ language standard on Windows and Linux.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Generate Qt meta-object code for classes using Q_OBJECT.
set(CMAKE_AUTOMOC ON)

# This skeleton uses only Qt Widgets (including Qt Core and Qt Gui).
find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

qt_add_executable(battleships
    src/main.cpp
    src/gui/mainwindow.h
    src/gui/mainwindow.cpp
)

# Do not create a separate console window for a Windows desktop build.
set_target_properties(battleships PROPERTIES WIN32_EXECUTABLE TRUE)

target_link_libraries(battleships PRIVATE Qt6::Widgets)

# Preserve UTF-8 literals when compiling with Microsoft's compiler.
if(MSVC)
    target_compile_options(battleships PRIVATE /utf-8)
endif()
target_compile_definitions(battleships PRIVATE
    BATTLESHIPS_VERSION="${PROJECT_VERSION}"
)

# Register a startup/menus/exit smoke test of the actual executable.
include(CTest)
if(BUILD_TESTING)
    add_test(NAME stage02_smoke COMMAND battleships --smoke-test)
    set_tests_properties(stage02_smoke PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 15
    )
endif()
