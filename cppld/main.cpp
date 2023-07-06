#include "lib/LinkerDriver.hpp"
//---------------------------------------------------------------------------
int main(int argc, const char* argv[]) {
    cppld::LinkerDriver linker;
    std::vector<std::string_view> args;
    for (size_t i{1}; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }
    linker.link(args);
}
//---------------------------------------------------------------------------
