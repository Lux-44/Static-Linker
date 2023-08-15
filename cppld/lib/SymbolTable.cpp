#include "lib/SymbolTable.hpp"
#include <iostream>
//#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
SymbolTable::SymbolDef& SymbolTable::operator[](const std::string& symName)
// Wraps a lookup in the symbol table which may create the entry
{
    return symbolTable[symName];
}
//---------------------------------------------------------------------------
bool LocalSymbolTable::addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<Section> section) {
    // TODO maybe check if name already in use
    symbolTable.emplace(name, SymbolDef{symbol, section});
    return true;
}
//---------------------------------------------------------------------------
bool GlobalSymbolTable::addGloblSymbol(SymbolDef& symbolDef, Elf64_Sym& symbol, std::shared_ptr<Section> section)
// Takes a reference to a SymbolDef in the symbolTable and a global symbol that may update that SymbolDef, returns false in case of an error
{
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
bool GlobalSymbolTable::addWeakSymbol(SymbolDef& symbolDef, Elf64_Sym& symbol, std::shared_ptr<Section> section)
// Takes a reference to a SymbolDef in the symbolTable and a weak symbol that may update that SymbolDef, returns false in case of an error
{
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
bool GlobalSymbolTable::addSymbol(SymbolDef& symbolDef, Elf64_Sym& symbol, std::shared_ptr<Section> section)
// Takes a reference to a SymbolDef in the symbolTable and a symbol that may update that SymbolDef, returns false in case of an error
{
    switch (ELF64_ST_BIND(symbol.st_info)) {
        case STB_GLOBAL:
            return addGloblSymbol(symbolDef, symbol, std::move(section));
        case STB_WEAK:
            return addWeakSymbol(symbolDef, symbol, std::move(section));
        default:
            // Should not be reachable
            return false;
            break;
    }
}
//---------------------------------------------------------------------------
} // namespace cppld