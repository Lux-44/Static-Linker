#include "lib/SymbolTable.hpp"
#include <iostream>
//#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
std::vector<std::string_view> SymbolTable::getGlobalUndef()
// Returns the names of all symbols which remain globally undefined and require archive search
{
    return std::vector<std::string_view>{};
}
//---------------------------------------------------------------------------

size_t SymbolTable::getSymTabSize()
// Returns the size of the symbol table in byte
{
    // Size of ELF64_Sym is 24 byte
    return symbolTable.size() * sizeof(Elf64_Sym);
}
//---------------------------------------------------------------------------
size_t SymbolTable::getStrTabSize()
// Returns the size of the string table needed for this symbol table in byte (missing first null byte)
{
    // Number of names for null bytes + sum over name bytes
    size_t size{symbolTable.size()};
    for (auto& it : symbolTable) {
        size += it.first.size();
    }
    return size;
}
//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
bool LocalSymbolTable::addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<Section>& section) {
    // TODO maybe check if name already in use
    symbolTable.emplace(name, SymbolDef{symbol, section});
    return true;
}
//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
bool GlobalSymbolTable::addGloblSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<Section>& section)
// Takes a reference to a SymbolDef in the symbolTable and a global symbol that may update that SymbolDef, returns false in case of an error
{
    // symDef may or may not be newly created
    auto& symbolDef{symbolTable[name]};

    if (symbol.st_shndx == SHN_UNDEF) {
        if (ELF64_ST_BIND(symbolDef.definition.st_info) == STB_WEAK) {
            //If SymbolDef weak, update binding
            symbolDef.definition.st_info = ELF64_ST_INFO(STB_GLOBAL, ELF64_ST_TYPE(symbolDef.definition.st_info));
        }
        //Else nothing happens
    } else {
        if (ELF64_ST_BIND(symbolDef.definition.st_info) == STB_GLOBAL && symbolDef.definition.st_shndx != SHN_UNDEF) {
            // If the symbol is already globally defined, error
            std::cerr << "ERROR: multiple global definitions of symbol" << std::endl;
            return false;
        } else {
            // If the symbol is weakly defined, or globally undefined, overwrite definition
            symbolDef.definition = symbol;
            symbolDef.section = std::move(section);
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool GlobalSymbolTable::addWeakSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<Section>& section)
// Takes a reference to a SymbolDef in the symbolTable and a weak symbol that may update that SymbolDef, returns false in case of an error
{
    // symDef may or may not be newly created
    auto& symbolDef{symbolTable[name]};

    // If weak symbol provides definition, but symbol table holds none, add definition
    if (symbol.st_shndx != SHN_UNDEF && symbolDef.definition.st_shndx == SHN_UNDEF) {
        // Do not overwrite the binding
        auto temp = ELF64_ST_BIND(symbolDef.definition.st_info);
        symbolDef.definition = symbol;
        symbolDef.section = std::move(section);
        symbolDef.definition.st_info = ELF64_ST_INFO(temp, ELF64_ST_TYPE(symbolDef.definition.st_info));
    }
    return true;
}
//---------------------------------------------------------------------------
bool GlobalSymbolTable::addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<Section>& section)
// Takes a reference to a SymbolDef in the symbolTable and a symbol that may update that SymbolDef, returns false in case of an error
{
    switch (ELF64_ST_BIND(symbol.st_info)) {
        case STB_GLOBAL:
            return addGloblSymbol(name, symbol, section);
        case STB_WEAK:
            return addWeakSymbol(name, symbol, section);
        default:
            // Should not be reachable
            return false;
            break;
    }
}
//---------------------------------------------------------------------------
} // namespace cppld