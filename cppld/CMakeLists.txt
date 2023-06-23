add_library(cppld CommandLine.cpp)
target_include_directories(cppld PUBLIC ${CMAKE_SOURCE_DIR})

add_clang_tidy_target(lint_cppld CommandLine.cpp)
add_dependencies(lint lint_cppld)
