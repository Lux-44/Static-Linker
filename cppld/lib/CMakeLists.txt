add_library(cppld_core Linker.cpp CommandLineParser.cpp FDWrapper.cpp FileMapping.cpp Module.cpp GlobalSymbolTable.cpp LocalSymbolTable.cpp InputSection.cpp OutputManager.cpp OutputSection.cpp SectionTable.cpp)
target_include_directories(cppld_core PUBLIC ${CMAKE_SOURCE_DIR})

add_clang_tidy_target(lint_cppld_core Linker.cpp CommandLineParser.cpp FDWrapper.cpp FileMapping.cpp Module.cpp GlobalSymbolTable.cpp LocalSymbolTable.cpp InputSection.cpp OutputManager.cpp OutputSection.cpp SectionTable.cpp)
add_dependencies(lint lint_cppld_core)
