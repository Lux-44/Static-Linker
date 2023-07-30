#ifndef H_lib_Module
#define H_lib_Module
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/OutputInfo.hpp"
#include "lib/Section.hpp"
#include "lib/SymbolTable.hpp"
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
struct Module {
    //---------------------------------------------------------------------------
    /// The mapped memory of the file
    void* map;
    //---------------------------------------------------------------------------
    /// The size of the mapped memory
    size_t mapSize;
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
    //---------------------------------------------------------------------------
    ~Module();
    //---------------------------------------------------------------------------
    Module(Module&&) noexcept = default;
    //---------------------------------------------------------------------------
    Module& operator=(Module&& other) noexcept = default;
    //---------------------------------------------------------------------------
    Module(const Module&) = delete;
    //---------------------------------------------------------------------------
    Module& operator=(const Module&) = delete;
    //---------------------------------------------------------------------------
    void processSymTab(Elf64_Shdr* symtabHdr, Elf64_Sym* symTab, char* symStrTab, SymbolTable& globSymTable);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif