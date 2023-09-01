#include "lib/Linker.hpp"
//---------------------------------------------------------------------------
int main(int argc, char** argv) {
    cppld::Linker linker;
    return linker.link(argc, argv);
}
//---------------------------------------------------------------------------
