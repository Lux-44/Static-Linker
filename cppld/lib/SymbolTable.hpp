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
        /// The default symbol definition is weak and undefined with all other attributes set to 0
        SymbolDef() : definition({0, ELF64_ST_INFO(STB_WEAK, STT_NOTYPE), STV_DEFAULT, SHN_UNDEF, 0, 0}) {}
        //---------------------------------------------------------------------------
        SymbolDef(Elf64_Sym& definition, std::shared_ptr<InputSection>& section) : definition(definition), section(section) {}
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Adds a symbol, returns a shared pointer to the SymbolDef
    virtual std::shared_ptr<SymbolDef> addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section) = 0;
    //---------------------------------------------------------------------------
    /// Returns the names of all symbols which remain globally undefined and require archive search
    //  std::vector<std::string_view> getGlobalUndef();
    //---------------------------------------------------------------------------
    /// Returns the size of the symbol table in byte
    virtual size_t getSymTabSize() = 0;
    //---------------------------------------------------------------------------
    /// Returns the size of the string table needed for this symbol table in byte (missing first null byte)
    virtual size_t getStrTabSize() = 0;
    //---------------------------------------------------------------------------
    /// Writes the symbol table to the file, constructs the strtab along with it
    virtual void writeSymTab(FDWrapper& outFile, std::vector<unsigned char>& strtab) = 0;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
/// Stores all local symbols that appear in any input files
class LocalSymbolTable : public SymbolTable {
    //---------------------------------------------------------------------------
    /// Collection of all local symbols with their name
    std::vector<std::pair<std::string, std::shared_ptr<SymbolDef>>> symbolTable;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Adds a symbol, returns a shared pointer to the SymbolDef
    std::shared_ptr<SymbolDef> addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section) override;
    //---------------------------------------------------------------------------
    /// Returns the size of the symbol table in byte
    size_t getSymTabSize() override;
    //---------------------------------------------------------------------------
    /// Returns the size of the string table needed for this symbol table in byte (missing first null byte)
    size_t getStrTabSize() override;
    //---------------------------------------------------------------------------
    void adjustSymbols(std::unordered_map<std::string_view, Elf64_Shdr>& outputShdrs);
    //---------------------------------------------------------------------------
    /// Writes the symbol table to the file with an additional null entry, constructs the strtab along with it
    void writeSymTab(FDWrapper& outFile, std::vector<unsigned char>& strtab) override;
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
    std::shared_ptr<SymbolDef> addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section) override;
    //---------------------------------------------------------------------------
    /// Returns the size of the symbol table in byte
    size_t getSymTabSize() override;
    //---------------------------------------------------------------------------
    /// Returns the size of the string table needed for this symbol table in byte (missing first null byte)
    size_t getStrTabSize() override;
    //---------------------------------------------------------------------------
    void adjustSymbols(std::unordered_map<std::string_view, Elf64_Shdr>& outputShdrs);
    //---------------------------------------------------------------------------
    /// Writes the symbol table to the file, constructs the strtab along with it
    void writeSymTab(FDWrapper& outFile, std::vector<unsigned char>& strtab) override;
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