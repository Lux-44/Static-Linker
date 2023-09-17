add_executable(tester Tester.cpp TestsBasic.cpp TestsCommandLine.cpp TestsMusl.cpp TestsMixed.cpp TestsLokal.cpp)
target_link_libraries(tester cppld_core GTest::GTest)
