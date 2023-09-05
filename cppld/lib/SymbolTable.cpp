#include "lib/SymbolTable.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Implementation of LocalSymbolTable
//---------------------------------------------------------------------------
std::shared_ptr<SymbolTable::SymbolDef> LocalSymbolTable::addSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section)
// Adds a symbol, returns a shared pointer to the SymbolDef
{
    auto symbolDef{std::make_shared<SymbolDef>(symbol, section)};
    symbolTable.emplace_back(std::string_view{name}, symbolDef);
    return symbolDef;
}
//---------------------------------------------------------------------------
size_t LocalSymbolTable::getSymTabSize()
/// Returns the size of the symbol table in byte
{
    return symbolTable.size();
}
//---------------------------------------------------------------------------
size_t LocalSymbolTable::getStrTabSize()
/// Returns the size of the string table needed for this symbol table in byte (missing first null byte)
{
    // Number of names for null bytes + sum over name bytes
    size_t size{symbolTable.size()};
    for (auto& it : symbolTable) {
        size += it.first.size();
    }
    return size;
}
//---------------------------------------------------------------------------
void LocalSymbolTable::adjustSymbols(std::unordered_map<std::string, Elf64_Shdr>& outputShdrs)
// Iterate over the symbol table and adjust values and shndxs
{
    for (auto& it : symbolTable) {
        auto& symDef{it.second};

        if (symDef->section) {
            //TODO add section offset as well, do this before writing
            symDef->definition.st_shndx = symDef->section->outSectIndex;
            assert((outputShdrs.contains(symDef->section->outSectName)) && "ERROR: A section referenced by a symbol is missing in output");
            symDef->definition.st_value += symDef->section->inSectOffset + outputShdrs[symDef->section->outSectName].sh_addr;
        } else {
            if (it.first == "_GLOBAL_OFFSET_TABLE_") {
                // The symbol is supposed to be linked to the .got
                assert((outputShdrs.contains(".got")) && "ERROR: A symbol _GLOBAL_OFFSET_TABLE_ exists, but no .got section has been generated");
                std::cout << "Adjusting got sym" << std::endl;
                symDef->definition.st_value = outputShdrs[".got"].sh_addr;
            } else {
                // Section the symbol used to refer to does not appear in output, becomes abs
                symDef->definition.st_shndx = SHN_ABS;
            }
        }
    }
}
//---------------------------------------------------------------------------
void LocalSymbolTable::writeSymTab(FDWrapper& outFile, std::vector<unsigned char>& strtab)
// Writes the symbol table to the file with an additional null entry, constructs the strtab along with it
{
    strtab.push_back('\0');
    Elf64_Sym nullEntry{0, 0, 0, 0, 0, SHN_UNDEF};
    write(outFile.fd, &nullEntry, sizeof(Elf64_Sym));

    for (auto& it : symbolTable) {
        auto& symDef{it.second};
        symDef->definition.st_name = strtab.size();

        for (auto& ch : it.first) {
            strtab.push_back(ch);
        }
        strtab.push_back('\0');

        write(outFile.fd, &symDef->definition, sizeof(Elf64_Sym));
    }
}
//---------------------------------------------------------------------------
/// Implementation of GlobalSymbolTable
//---------------------------------------------------------------------------
std::shared_ptr<SymbolTable::SymbolDef> GlobalSymbolTable::addGlobalSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section)
// Adds a global symbol, returns a shared pointer to the SymbolDef, throws an std::runtime_error in case of definition conflicts
{
    if (name == "__init_tls") {
        std::cout << "global __init_tls" << std::endl;
    }
    if (!symbolTable.contains(name)) {
        // If the symbol does not exist in the table, put a new default constructed definition in
        symbolTable[name] = std::make_shared<SymbolDef>(SymbolDef{});
    }
    auto& symbolDef = symbolTable[name];

    if (symbol.st_shndx == SHN_UNDEF) {
        if (name == "__init_tls") {
            std::cout << "undef __init_tls" << std::endl;
        }
        if (ELF64_ST_BIND(symbolDef->definition.st_info) == STB_WEAK) {
            // If SymbolDef weak, update binding
            auto type{ELF64_ST_TYPE(symbolDef->definition.st_info)};
            symbolDef->definition.st_info = ELF64_ST_INFO(STB_GLOBAL, type);
        }
        // Else nothing happens
    } else {
        if (name == "__init_tls") {
            std::cout << "def __init_tls" << std::endl;
        }
        if (!symbolDef->weakDef && ELF64_ST_BIND(symbolDef->definition.st_info) == STB_GLOBAL && symbolDef->definition.st_shndx != SHN_UNDEF) {
            // If the symbol is already globally defined, error
            //TODO no exceptions pls
            throw std::runtime_error("ERROR: multiple global definitions of symbol " + std::string{name});
        } else {
            // If the symbol is weakly defined, or globally undefined, overwrite definition
            symbolDef->definition = symbol;
            symbolDef->section = section;
            // The definition is now no longer weak
            symbolDef->weakDef = false;
        }
    }
    return symbolDef;
}
//---------------------------------------------------------------------------
std::shared_ptr<SymbolTable::SymbolDef> GlobalSymbolTable::addWeakSymbol(std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section)
// Adds a weak symbol, returns a shared pointer to the SymbolDef
{
    if (!symbolTable.contains(name)) {
        // If the symbol does not exist in the table, put a new default constructed definition in
        symbolTable[name] = std::make_shared<SymbolDef>(SymbolDef{});
    }
    auto& symbolDef = symbolTable[name];

    // If weak symbol provides definition, but symbol table holds none, add definition
    if (symbol.st_shndx != SHN_UNDEF && symbolDef->definition.st_shndx == SHN_UNDEF) {
        if (name == "__init_tls") {
            std::cout << "weak def __init_tls" << std::endl;
        }
        // Do not overwrite the binding
        auto temp = ELF64_ST_BIND(symbolDef->definition.st_info);
        symbolDef->definition = symbol;
        symbolDef->section = section;
        symbolDef->definition.st_info = ELF64_ST_INFO(temp, ELF64_ST_TYPE(symbolDef->definition.st_info));
        // The symbol is only weakly defined
        symbolDef->weakDef = true;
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
            return std::shared_ptr<SymbolDef>(nullptr);
            break;
    }
}
//---------------------------------------------------------------------------
bool GlobalSymbolTable::isGlobalUndef(const std::string& name) {
    return (symbolTable.contains(name) && ELF64_ST_BIND(symbolTable[name]->definition.st_info) && symbolTable[name]->definition.st_shndx == SHN_UNDEF);
}
//---------------------------------------------------------------------------
size_t GlobalSymbolTable::getSymTabSize()
// Returns the size of the symbol table in byte
{
    return symbolTable.size() * sizeof(Elf64_Sym);
}
//---------------------------------------------------------------------------
size_t GlobalSymbolTable::getStrTabSize()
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
void GlobalSymbolTable::adjustSymbols(std::unordered_map<std::string, Elf64_Shdr>& outputShdrs)
// Iterate over the symbol table and adjust values and shndxs
{
    for (auto& it : symbolTable) {
        auto& symDef{it.second};

        if (symDef->section) {
            symDef->definition.st_shndx = symDef->section->outSectIndex;
            assert((outputShdrs.contains(symDef->section->outSectName)) && "ERROR: A section referenced by a symbol is missing in output");
            symDef->definition.st_value += symDef->section->inSectOffset + outputShdrs[symDef->section->outSectName].sh_addr;
        } else {
            if (symDef->definition.st_shndx != SHN_UNDEF) {
                // Section the symbol used to refer to does not appear in output, becomes abs
                symDef->definition.st_shndx = SHN_ABS;
            }
        }
    }
}
//---------------------------------------------------------------------------
void GlobalSymbolTable::writeSymTab(FDWrapper& outFile, std::vector<unsigned char>& strtab)
// Writes the symbol table to the file, constructs the strtab along with it
{
    for (auto& it : symbolTable) {
        auto& symDef{it.second};
        symDef->definition.st_name = strtab.size();

        for (auto& ch : it.first) {
            strtab.push_back(ch);
        }
        strtab.push_back('\0');
        write(outFile.fd, &symDef->definition, sizeof(Elf64_Sym));
    }
}
//---------------------------------------------------------------------------
bool GlobalSymbolTable::contains(std::string& name)
// Wraps a contains() call into the symbol table
{
    return symbolTable.contains(name);
}
//---------------------------------------------------------------------------
std::shared_ptr<SymbolTable::SymbolDef>& GlobalSymbolTable::operator[](std::string& name)
// Wraps a [] access into the symbol table
{
    return symbolTable[name];
}
//---------------------------------------------------------------------------
Elf64_Addr GlobalSymbolTable::getEntryAddr(std::string& name)
// Return the address of the entry symbol if it is in the table, else 0
{
    if (symbolTable.contains(name)) {
        return symbolTable[name]->definition.st_value;
    }
    return 0;
}
//---------------------------------------------------------------------------
} // namespace cppld