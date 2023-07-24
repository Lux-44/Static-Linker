#ifndef H_lib_Module
#define H_lib_Module
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/SymbolTable.hpp"
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
struct Module {
    //---------------------------------------------------------------------------
    const std::string_view fileName;
    Elf64_Ehdr* header;
    // TODO vector of sections

    std::vector<SymbolTable::SymbolRef> globSyms;

    Module(std::string_view fileName, const FDWrapper&, SymbolTable& globSymTable);
    //~Module();
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif