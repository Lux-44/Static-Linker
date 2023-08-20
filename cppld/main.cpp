#include "lib/Linker.hpp"
//---------------------------------------------------------------------------
int main(int argc, const char* argv[]) {
    cppld::Linker linker;
    std::vector<std::string_view> args;
    for (int i{1}; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }
    return linker.link(args);
}
//---------------------------------------------------------------------------
