#include "gtest/gtest.h"
#include "lib/CommandLineParser.hpp"
//---------------------------------------------------------------------------
using namespace cppld;
//---------------------------------------------------------------------------
TEST(TestCommandLineParser, InputAndLibs) {
    /* std::vector<std::string> argstrings{"ld", "--start-group", "-dy", "test.o", "test.a", "-l", "namespec", "-dn", "--library=namespec2", "-L", "libpath"};
    char* args[11];
    for (size_t i{0}; i < argstrings.size(); ++i) {
        char arr[50] = {'\0'};
        args[i] = arr;
        argstrings[i].copy(args[i], argstrings[i].size());
        std::cout << args[i] << std::endl;
    }
    auto settings{CommandLineParser::parseArguments(11, args)};
    ASSERT_EQ(settings.outputFile, "a.out");
    ASSERT_EQ(settings.entrySymbol, "_start");
    std::vector<CommandLineParser::LibSpecs> libExp{{"namespec", true}, {"namespec2", false}};
    ASSERT_EQ(settings.libraries, libExp);
    std::vector<std::string> inExp{"test.o", "test.a"};
    ASSERT_EQ(settings.inputFiles, inExp);
    std::vector<std::string> dirExp{"libpath"};
    ASSERT_EQ(settings.searchdirs, dirExp);*/
}
//---------------------------------------------------------------------------
TEST(TestCommandLineParser, Stack) {
    /*std::vector<std::string_view> args{
        "--push-state", "-dn", "--pop-state", "-o", "cat.out", "-e", "_miau"};
    auto settings{CommandLineParser::parseArguments(args)};
    ASSERT_EQ(settings.outputFile, "cat.out");
    ASSERT_EQ(settings.entrySymbol, "_miau");
    ASSERT_EQ(settings.dynamicEnabled, true);*/
}
//---------------------------------------------------------------------------