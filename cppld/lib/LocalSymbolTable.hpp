#ifndef H_lib_LocalSymbolTable
#define H_lib_LocalSymbolTable
//---------------------------------------------------------------------------
#include "lib/SymbolDef.hpp"
#include <memory>
#include <string>
#include <utility>
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// A collection of local symbols, where names can occur more than once
class LocalSymbolTable {
    //---------------------------------------------------------------------------
    /// Collection of all local symbols with their name, may include multiple symbols of the same name
    std::vector<std::pair<std::string, std::shared_ptr<SymbolDef>>> symbolTable;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Adds a symbol, returns a shared pointer to the SymbolDef
    std::shared_ptr<SymbolDef> addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section);
    //---------------------------------------------------------------------------
    /// Returns the size of the symbol table in byte
    size_t getSymTabSize();
    //---------------------------------------------------------------------------
    /// Returns the size of the string table needed for this symbol table in byte (missing first null byte)
    size_t getStrTabSize();
    //---------------------------------------------------------------------------
    /// Iterate over the symbol table and adjust values and shndxs
    void adjustSymbols(std::unordered_map<std::string, Elf64_Shdr>& outputShdrs);
    //---------------------------------------------------------------------------
    /// Writes the symbol table to the file with an additional null entry, constructs the strtab along with it
    void writeSymTab(FDWrapper& outFile, std::vector<unsigned char>& strtab);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif