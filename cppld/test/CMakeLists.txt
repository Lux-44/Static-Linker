add_executable(tester Tester.cpp TestsBasic.cpp TestsMusl.cpp)
target_link_libraries(tester cppld_core GTest::GTest)
