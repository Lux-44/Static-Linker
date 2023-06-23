
set(LIB_SOURCES CommandLine.cpp)

add_library(cppld ${LIB_SOURCES})
target_include_directories(cppld PUBLIC ${CMAKE_SOURCE_DIR})

add_clang_tidy_target(lint_cppld ${LIB_SOURCES})
add_dependencies(lint lint_cppld)