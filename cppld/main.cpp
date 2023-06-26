#include "lib/CommandLine.hpp"
//---------------------------------------------------------------------------
int main(int argc, const char* argv[]) {
    cppld::CommandLine commandLine;
    commandLine.parseArguments(argc, argv);
}
//---------------------------------------------------------------------------
