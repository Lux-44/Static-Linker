add_library(cppld_core LinkerDriver.cpp CommandLineParser.cpp ELFReader.cpp)
target_include_directories(cppld_core PUBLIC ${CMAKE_SOURCE_DIR})

add_clang_tidy_target(lint_cppld_core LinkerDriver.cpp CommandLineParser.cpp ELFReader.cpp)
add_dependencies(lint lint_cppld_core)
