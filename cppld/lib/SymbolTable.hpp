#ifndef H_lib_SymbolTable
#define H_lib_SymbolTable
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/InputSection.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
class SymbolTable {
    //---------------------------------------------------------------------------
    public:
    friend class RelocationSection;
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
        SymbolDef(SymbolDef&&) noexcept = default;
        SymbolDef& operator=(SymbolDef&& other) noexcept = default;
        //---------------------------------------------------------------------------
        SymbolDef(const SymbolDef&) = delete;
        SymbolDef& operator=(const SymbolDef&) = delete;
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    protected:
    //---------------------------------------------------------------------------
    //TODO change this for local because multimap
    /// Mapping of symbol name to definition
    std::unordered_map<std::string, std::shared_ptr<SymbolDef>> symbolTable;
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
    size_t getSymTabSize();
    //---------------------------------------------------------------------------
    /// Returns the size of the string table needed for this symbol table in byte (missing first null byte)
    size_t getStrTabSize();
    //---------------------------------------------------------------------------
    /// Writes the symbol table to the file, constructs the strtab along with it
    virtual void writeSymTab(FDWrapper& outFile, std::vector<unsigned char>& strtab);
    //---------------------------------------------------------------------------
    Elf64_Addr getEntry(std::string& name);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
/// Stores all local symbols that appear in any input files
class LocalSymbolTable : public SymbolTable {
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Adds a symbol, returns a shared pointer to the SymbolDef
    std::shared_ptr<SymbolDef> addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section) override;
    //---------------------------------------------------------------------------
    /// Returns the first index of a non-local symbol
    Elf64_Word getSeparatorIndex();
    //---------------------------------------------------------------------------
    /// Writes the symbol table to the file with an additional null entry, constructs the strtab along with it
    void writeSymTab(FDWrapper& outFile, std::vector<unsigned char>& strtab) override;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
/// Stores all global or weak symbols that appear in any input files and handles symbol resolution
class GlobalSymbolTable : public SymbolTable {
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
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif