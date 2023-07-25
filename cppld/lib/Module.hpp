#ifndef H_lib_Module
#define H_lib_Module
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/Section.hpp"
#include "lib/SymbolTable.hpp"
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
struct Module {
    //---------------------------------------------------------------------------
    /// The name of the file
    const std::string_view fileName;
    //---------------------------------------------------------------------------
    /// A map of all sections within the file
    std::unordered_map<std::string, Section> sectionTable;
    //---------------------------------------------------------------------------
    /// All the symbol referenced in the file
    std::vector<SymbolTable::SymbolRef> symTableFile;
    //---------------------------------------------------------------------------
    Module(std::string_view fileName, const FDWrapper&, SymbolTable& globSymTable);
    //~Module();
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif