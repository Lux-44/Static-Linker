add_library(cppld_core CommandLine.cpp)
target_include_directories(cppld_core PUBLIC ${CMAKE_SOURCE_DIR})

add_clang_tidy_target(lint_cppld_core CommandLine.cpp)
add_dependencies(lint lint_cppld_core)
