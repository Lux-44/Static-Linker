#include "lib/Linker.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
void LinkerDriver::link(std::vector<std::string_view>& args) {
    auto settings{CommandLineParser::parseArguments(args)};
    if (errno == EINVAL) {
        return;
    }

    //process input files
}
//---------------------------------------------------------------------------
} // namespace cppld
