#include "lib/Linker.hpp"
#include "lib/ELFReader.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
void LinkerDriver::link(std::vector<std::string_view>& args) {
    settings = CommandLineParser::parseArguments(args);
    if (errno == EINVAL) {
        return;
    }

    ELFReader elfReader;
    for (const auto& file : settings.inputFiles) {
        elfReader.attemptProcessFile(file);
    }
    //TODO merge elf reader into this
}
//---------------------------------------------------------------------------
} // namespace cppld
