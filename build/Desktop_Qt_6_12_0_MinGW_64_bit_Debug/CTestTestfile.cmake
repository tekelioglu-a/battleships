# CMake generated Testfile for 
# Source directory: C:/QtProjects/battleships
# Build directory: C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(stage03_core "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage03")
set_tests_properties(stage03_core PROPERTIES  TIMEOUT "60" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;78;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage04_rules "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage04")
set_tests_properties(stage04_rules PROPERTIES  TIMEOUT "60" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;79;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage05_exhaustive "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage05")
set_tests_properties(stage05_exhaustive PROPERTIES  TIMEOUT "240" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;80;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage06_boards "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_board_tests.exe")
set_tests_properties(stage06_boards PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT "30" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;96;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage02_smoke "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships.exe" "--smoke-test")
set_tests_properties(stage02_smoke PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT "15" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;102;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
