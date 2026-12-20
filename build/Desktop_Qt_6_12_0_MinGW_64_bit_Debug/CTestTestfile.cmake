# CMake generated Testfile for 
# Source directory: C:/QtProjects/battleships
# Build directory: C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(stage02_smoke "C:/QtProjects/battleships/build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/battleships.exe" "--smoke-test")
set_tests_properties(stage02_smoke PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT "15" _BACKTRACE_TRIPLES "C:/QtProjects/battleships/CMakeLists.txt;38;add_test;C:/QtProjects/battleships/CMakeLists.txt;0;")
