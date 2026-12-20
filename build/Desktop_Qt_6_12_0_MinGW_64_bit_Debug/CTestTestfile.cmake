# CMake generated Testfile for 
# Source directory: C:/QtProjects/battleships
# Build directory: C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(stage03_core "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage03")
set_tests_properties(stage03_core PROPERTIES  TIMEOUT "60" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;109;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage04_rules "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage04")
set_tests_properties(stage04_rules PROPERTIES  TIMEOUT "60" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;110;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage05_exhaustive "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage05")
set_tests_properties(stage05_exhaustive PROPERTIES  TIMEOUT "240" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;111;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage07_deployment_core "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage07")
set_tests_properties(stage07_deployment_core PROPERTIES  TIMEOUT "240" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;112;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage08_combat_core "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage08")
set_tests_properties(stage08_combat_core PROPERTIES  TIMEOUT "240" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;113;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage09_ai "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage09")
set_tests_properties(stage09_ai PROPERTIES  TIMEOUT "240" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;114;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage10_probability "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_regression_tests.exe" "--suite" "stage10")
set_tests_properties(stage10_probability PROPERTIES  TIMEOUT "240" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;115;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage06_boards "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_board_tests.exe")
set_tests_properties(stage06_boards PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT "30" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;132;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage07_deployment_gui "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_deployment_tests.exe")
set_tests_properties(stage07_deployment_gui PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT "45" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;148;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage08_combat_gui "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_combat_tests.exe" "--suite" "stage08")
set_tests_properties(stage08_combat_gui PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT "60" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;165;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage09_difficulty_gui "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_combat_tests.exe" "--suite" "stage09")
set_tests_properties(stage09_difficulty_gui PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT "60" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;166;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage10_heatmap_gui "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_heatmap_tests.exe")
set_tests_properties(stage10_heatmap_gui PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT "60" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;183;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage10a_i18n_gui "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships_i18n_tests.exe")
set_tests_properties(stage10a_i18n_gui PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT "30" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;198;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
add_test(stage02_smoke "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships.exe" "--smoke-test")
set_tests_properties(stage02_smoke PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT "15" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;203;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
