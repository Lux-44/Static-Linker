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
        Elf64_Sym definition;
        //---------------------------------------------------------------------------
        /// Pointer to the section it is relative to
        std::unique_ptr<Section> section;
        //---------------------------------------------------------------------------
        /// The default symbol definition is weak and undefined with all other attributes set to 0
        SymbolDef() : definition({0, ELF64_ST_INFO(STB_WEAK, STT_NOTYPE), STV_DEFAULT, SHN_UNDEF, 0, 0}) {}
        //---------------------------------------------------------------------------
        SymbolDef(SymbolDef&&) noexcept = default;
        SymbolDef& operator=(SymbolDef&& other) noexcept = default;
        //---------------------------------------------------------------------------
        SymbolDef(const SymbolDef&) = default;
        SymbolDef& operator=(const SymbolDef&) = default;
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    struct SymbolRef {
        //---------------------------------------------------------------------------
        // Elf64_Sym reference;
        std::unique_ptr<SymbolDef> symbolDef;
        //---------------------------------------------------------------------------
        SymbolRef(SymbolDef& symbolDef) : symbolDef(std::move(std::make_unique<SymbolDef>(symbolDef))) {}
        //  SymbolRef(Elf64_Sym& reference, SymbolDef& symbolDef) : reference(reference), symbolDef(std::make_unique<SymbolDef>(symbolDef)) {}
        //---------------------------------------------------------------------------
        SymbolRef(SymbolRef&&) noexcept = default;
        SymbolRef& operator=(SymbolRef&& other) noexcept = default;
        //---------------------------------------------------------------------------
        SymbolRef(const SymbolRef&) = delete;
        SymbolRef& operator=(const SymbolRef&) = delete;
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    private:
    //---------------------------------------------------------------------------
    /// Stores all global or weak symbols that appear in any input files
    std::unordered_map<std::string, SymbolDef> symbolTable;
    //---------------------------------------------------------------------------
    /// Stores a mapping to pointers to all undefined symbols
    // THis cannot work, entries may be created on the outside!!!!!
    // TODO
    std::unordered_map<std::string, std::unique_ptr<SymbolDef>> undefSymbols;
    //---------------------------------------------------------------------------
    /// Takes a reference to a SymbolDef in the symbolTable and a global symbol that may update that SymbolDef, returns false in case of an error
    bool addGloblSymbol(SymbolDef& symbolDef, Elf64_Sym& symbol, std::unique_ptr<Section>&& section);
    //---------------------------------------------------------------------------
    /// Takes a reference to a SymbolDef in the symbolTable and a weak symbol that may update that SymbolDef, returns false in case of an error
    bool addWeakSymbol(SymbolDef& symbolDef, Elf64_Sym& symbol, std::unique_ptr<Section>&& section);
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Wraps a lookup in the symbol table which may create the entry
    SymbolDef& lookupSymbol(const std::string&);
    //---------------------------------------------------------------------------
    /// Takes a reference to a SymbolDef in the symbolTable and a symbol that may update that SymbolDef, returns false in case of an error
    bool addSymbol(SymbolDef& symbolDef, Elf64_Sym& symbol, std::unique_ptr<Section>&& section);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif