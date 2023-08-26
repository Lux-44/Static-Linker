#include "lib/SymbolTable.hpp"
#include <iostream>
#include <stdexcept>
//#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/*std::vector<std::string_view> SymbolTable::getGlobalUndef()
// Returns the names of all symbols which remain globally undefined and require archive search
{
    return std::vector<std::string_view>{};
}*/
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
void SymbolTable::writeSymTab(FDWrapper& outFile) {
    for (auto& it : symbolTable) {
        auto& symDef{it.second};

        if (symDef->section) {
            // TODO is this a place for relocation?
            symDef->definition.st_shndx = symDef->section->OutSectIndex;
            symDef->definition.st_value += symDef->section->OutSectOffset;
        } else {
            // Section the symbol used to refer to does not appear in output
        }
        write(outFile.fd, &symDef->definition, sizeof(Elf64_Sym));
    }
}
//---------------------------------------------------------------------------
void SymbolTable::writeStrTab(FDWrapper& outFile, size_t indOffset) {
    std::string nullByte{0};
    if (indOffset == 0) {
        //First symtab to write, needs to write initial null byte
        write(outFile.fd, &nullByte, 1);
    }
    /* for (auto& it : symbolTable) {
        // TODO a symbol needs its index as a name, writing symtab first is an issue
        // write name, give index to symbol
    }*/
}
//---------------------------------------------------------------------------
/// Implementation of LocalSymbolTable
//---------------------------------------------------------------------------
std::shared_ptr<SymbolTable::SymbolDef> LocalSymbolTable::addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section)
// Adds a symbol, returns a shared pointer to the SymbolDef
{
    // TODO maybe check if name already in use
    auto symbolRef{std::make_shared<SymbolDef>(SymbolDef{symbol, section})};
    symbolTable.emplace(std::string_view{name}, symbolRef);
    return symbolRef;
}
//---------------------------------------------------------------------------
Elf64_Word LocalSymbolTable::getSeparatorIndex()
// Returns the first index of a non-local symbol
{
    // Returns the number of local symbols + 1 for the first symbol table entry
    return symbolTable.size() + 1;
}
//---------------------------------------------------------------------------
/// Implementation of GlobalSymbolTable
//---------------------------------------------------------------------------
std::shared_ptr<SymbolTable::SymbolDef> GlobalSymbolTable::addGlobalSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section)
// Adds a global symbol, returns a shared pointer to the SymbolDef, throws an std::runtime_error in case of definition conflicts
{
    // symDef may or may not be newly created
    auto symbolDef{symbolTable[name]};

    if (symbol.st_shndx == SHN_UNDEF) {
        if (ELF64_ST_BIND(symbolDef->definition.st_info) == STB_WEAK) {
            //If SymbolDef weak, update binding
            symbolDef->definition.st_info = ELF64_ST_INFO(STB_GLOBAL, ELF64_ST_TYPE(symbolDef->definition.st_info));
        }
        //Else nothing happens
    } else {
        if (ELF64_ST_BIND(symbolDef->definition.st_info) == STB_GLOBAL && symbolDef->definition.st_shndx != SHN_UNDEF) {
            // If the symbol is already globally defined, error
            throw std::runtime_error("ERROR: multiple global definitions of symbol " + name);
        } else {
            // If the symbol is weakly defined, or globally undefined, overwrite definition
            symbolDef->definition = symbol;
            symbolDef->section = std::move(section);
        }
    }
    return symbolDef;
}
//---------------------------------------------------------------------------
std::shared_ptr<SymbolTable::SymbolDef> GlobalSymbolTable::addWeakSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section)
// Adds a weak symbol, returns a shared pointer to the SymbolDef
{
    // symDef may or may not be newly created
    auto symbolDef{symbolTable[name]};

    // If weak symbol provides definition, but symbol table holds none, add definition
    if (symbol.st_shndx != SHN_UNDEF && symbolDef->definition.st_shndx == SHN_UNDEF) {
        // Do not overwrite the binding
        auto temp = ELF64_ST_BIND(symbolDef->definition.st_info);
        symbolDef->definition = symbol;
        symbolDef->section = std::move(section);
        symbolDef->definition.st_info = ELF64_ST_INFO(temp, ELF64_ST_TYPE(symbolDef->definition.st_info));
    }
    return symbolDef;
}
//---------------------------------------------------------------------------
std::shared_ptr<SymbolTable::SymbolDef> GlobalSymbolTable::addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section)
// Adds a global or weak symbol, returns a shared pointer to the SymbolDef
{
    switch (ELF64_ST_BIND(symbol.st_info)) {
        case STB_GLOBAL:
            return addGlobalSymbol(name, symbol, section);
        case STB_WEAK:
            return addWeakSymbol(name, symbol, section);
        default:
            // Should not be reachable
            return std::make_shared<SymbolDef>();
            break;
    }
}
//---------------------------------------------------------------------------
} // namespace cppld