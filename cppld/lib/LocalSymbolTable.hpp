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
    /// Stores a symbol name and its definition
    struct LocalSymEntry {
        //---------------------------------------------------------------------------
        const std::string name;
        //---------------------------------------------------------------------------
        std::shared_ptr<SymbolDef> symDef;
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    /// Collection of all local symbols with their name, may include multiple symbols of the same name
    std::vector<LocalSymEntry> symbolTable;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Adds a symbol, returns a shared pointer to the SymbolDef
    std::shared_ptr<SymbolDef> addSymbol(const std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section);
    //---------------------------------------------------------------------------
    /// Returns the size of the symbol table in byte (missing first null entry)
    size_t getSymTabSize();
    //---------------------------------------------------------------------------
    /// Returns the number of symbols
    size_t getNumber();
    //---------------------------------------------------------------------------
    /// Returns the size of the string table needed for this symbol table in byte (missing first null byte)
    size_t getStrTabSize();
    //---------------------------------------------------------------------------
    /// Iterate over the symbol table and adjust values and shndxs
    void adjustSymbols(const std::string& gotSectName, std::unordered_map<std::string, Elf64_Shdr>& outputShdrs, const std::string& gotSymName);
    //---------------------------------------------------------------------------
    /// Writes the symbol table to the file with an additional null entry, constructs the strtab along with it
    void writeSymTab(FDWrapper& outFile, std::vector<unsigned char>& strtab);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif