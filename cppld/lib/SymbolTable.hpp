#ifndef H_lib_SymbolTable
#define H_lib_SymbolTable
//---------------------------------------------------------------------------
#include "lib/Section.hpp"
#include <memory>
#include <string>
#include <unordered_map>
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
        std::shared_ptr<Section> section;
        //---------------------------------------------------------------------------
        /// The default symbol definition is weak and undefined with all other attributes set to 0
        SymbolDef() : definition({0, ELF64_ST_INFO(STB_WEAK, STT_NOTYPE), STV_DEFAULT, SHN_UNDEF, 0, 0}) {}
        //---------------------------------------------------------------------------
        SymbolDef(Elf64_Sym& definition, std::shared_ptr<Section>& section) : definition(definition), section(section) {}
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
    /// Mapping of symbol name to definition
    std::unordered_map<std::string, SymbolDef> symbolTable;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Wraps a lookup in the symbol table which may create the entry
    SymbolDef& operator[](const std::string&);
    //---------------------------------------------------------------------------
    /// Returns the size of the symbol table in byte
    size_t getSymTabSize();
    //---------------------------------------------------------------------------
    /// Returns the size of the string table needed for this symbol table in byte (missing first null byte)
    size_t getStrTabSize();
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
/// Stores all local symbols that appear in any input files
class LocalSymbolTable : public SymbolTable {
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    bool addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<Section>& section);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
/// Stores all global or weak symbols that appear in any input files and handles symbol resolution
class GlobalSymbolTable : public SymbolTable {
    //---------------------------------------------------------------------------
    /// Takes a reference to a SymbolDef in the symbolTable and a global symbol that may update that SymbolDef, returns false in case of an error
    bool addGloblSymbol(SymbolDef& symbolDef, Elf64_Sym& symbol, std::shared_ptr<Section>& section);
    //---------------------------------------------------------------------------
    /// Takes a reference to a SymbolDef in the symbolTable and a weak symbol that may update that SymbolDef, returns false in case of an error
    bool addWeakSymbol(SymbolDef& symbolDef, Elf64_Sym& symbol, std::shared_ptr<Section>& section);
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Takes a reference to a SymbolDef in the symbolTable and a symbol that may update that SymbolDef, returns false in case of an error
    bool addSymbol(SymbolDef& symbolDef, Elf64_Sym& symbol, std::shared_ptr<Section>& section);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif