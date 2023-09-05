#ifndef H_lib_SymbolTable
#define H_lib_SymbolTable
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/InputSection.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
class SymbolTable {
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    struct SymbolDef {
        //---------------------------------------------------------------------------
        /// The symbol definition
        Elf64_Sym definition;
        //---------------------------------------------------------------------------
        /// Pointer to the section it is relative to
        std::shared_ptr<InputSection> section;
        //---------------------------------------------------------------------------
        /// True iff the symbol has been only weakly defined, due to global references the definition may not reflect this
        bool weakDef;
        //---------------------------------------------------------------------------
        /// The default symbol definition is weak and undefined with all other attributes set to 0
        SymbolDef() : definition({0, ELF64_ST_INFO(STB_WEAK, STT_NOTYPE), STV_DEFAULT, SHN_UNDEF, 0, 0}) {}
        //---------------------------------------------------------------------------
        SymbolDef(Elf64_Sym& definition, std::shared_ptr<InputSection>& section) : definition(definition), section(section), weakDef(false) {}
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    virtual ~SymbolTable() = default;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
/// Stores all local symbols that appear in any input files
class LocalSymbolTable : public SymbolTable {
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
/// Stores all global or weak symbols that appear in any input files and handles symbol resolution
class GlobalSymbolTable : public SymbolTable {
    //---------------------------------------------------------------------------
    /// Mapping of symbol name to definition
    std::unordered_map<std::string, std::shared_ptr<SymbolDef>> symbolTable;
    //---------------------------------------------------------------------------
    /// Adds a global symbol, returns a shared pointer to the SymbolDef, throws an std::runtime_error in case of definition conflicts
    std::shared_ptr<SymbolDef> addGlobalSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section);
    //---------------------------------------------------------------------------
    /// Adds a weak symbol, returns a shared pointer to the SymbolDef
    std::shared_ptr<SymbolDef> addWeakSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section);
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Adds a global or weak symbol, returns a shared pointer to the SymbolDef
    std::shared_ptr<SymbolDef> addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section);
    //---------------------------------------------------------------------------
    /// Returns true iff there is a symbol of the provided name which is globally undefined
    bool isGlobalUndef(const std::string& name);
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
    /// Writes the symbol table to the file, constructs the strtab along with it
    void writeSymTab(FDWrapper& outFile, std::vector<unsigned char>& strtab);
    //---------------------------------------------------------------------------
    /// Wraps a contains() call into the symbol table
    bool contains(std::string& name);
    //---------------------------------------------------------------------------
    /// Wraps a [] access into the symbol table
    std::shared_ptr<SymbolDef>& operator[](std::string& name);
    //---------------------------------------------------------------------------
    /// Return the address of the entry symbol if it is in the table, else 0
    Elf64_Addr getEntryAddr(std::string& name);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif