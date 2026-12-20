# CMake generated Testfile for 
# Source directory: C:/QtProjects/battleships
# Build directory: C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(stage03_core "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage03")
set_tests_properties(stage03_core PROPERTIES  TIMEOUT "60" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;74;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage04_rules "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage04")
set_tests_properties(stage04_rules PROPERTIES  TIMEOUT "60" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;75;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage05_exhaustive "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage05")
set_tests_properties(stage05_exhaustive PROPERTIES  TIMEOUT "240" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;76;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage02_smoke "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships.exe" "--smoke-test")
set_tests_properties(stage02_smoke PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT "15" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;82;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
