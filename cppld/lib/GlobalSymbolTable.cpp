#include "lib/GlobalSymbolTable.hpp"
#include "lib/OutputSection.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
std::shared_ptr<SymbolDef> GlobalSymbolTable::addGlobalSymbol(const std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section)
// Adds a global symbol, returns a shared pointer to the SymbolDef, throws an std::runtime_error in case of definition conflicts
{
    if (!symbolTable.contains(name)) {
        // If the symbol does not exist in the table, put a new default constructed entry in
        symbolTable[name] = std::make_shared<SymbolDef>(SymbolDef{});
    }
    auto& symbolDef = symbolTable[name];

    if (symbol.st_shndx == SHN_UNDEF) {
        if (ELF64_ST_BIND(symbolDef->definition.st_info) == STB_WEAK) {
            // If SymbolDef weak, update binding
            auto type{ELF64_ST_TYPE(symbolDef->definition.st_info)};
            symbolDef->definition.st_info = ELF64_ST_INFO(STB_GLOBAL, type);
        }
        // Else nothing happens
    } else {
        if (!symbolDef->weakDef && ELF64_ST_BIND(symbolDef->definition.st_info) == STB_GLOBAL && symbolDef->definition.st_shndx != SHN_UNDEF) {
            // If the symbol is already globally defined, error
            //TODO no exceptions pls
            throw std::runtime_error("ERROR: multiple global definitions of symbol " + std::string{name});
        } else {
            // If the symbol is weakly defined, or globally undefined, overwrite definition
            symbolDef->definition = symbol;
            symbolDef->section = section;

            // The definition is not weak
            symbolDef->weakDef = false;
        }
    }
    return symbolDef;
}
//---------------------------------------------------------------------------
std::shared_ptr<SymbolDef> GlobalSymbolTable::addWeakSymbol(const std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section)
// Adds a weak symbol, returns a shared pointer to the SymbolDef
{
    if (!symbolTable.contains(name)) {
        // If the symbol does not exist in the table, put a new default constructed definition in
        symbolTable[name] = std::make_shared<SymbolDef>(SymbolDef{});
    }
    auto& symbolDef = symbolTable[name];

    // If weak symbol provides definition, but symbol table holds none, add definition
    if (symbol.st_shndx != SHN_UNDEF && symbolDef->definition.st_shndx == SHN_UNDEF) {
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
std::shared_ptr<SymbolDef> GlobalSymbolTable::addSymbol(const std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section)
// Adds a global or weak symbol, returns a shared pointer to the SymbolDef
{
    switch (ELF64_ST_BIND(symbol.st_info)) {
        case STB_GLOBAL:
            return addGlobalSymbol(name, symbol, section);
        case STB_WEAK:
            return addWeakSymbol(name, symbol, section);
        default:
            assert(false && "ERROR: attempted to add symbol that is not weak or global to global symbol table");
            break;
    }
}
//---------------------------------------------------------------------------
bool GlobalSymbolTable::isGlobalUndef(const std::string& name) {
    return (symbolTable.contains(name) && ELF64_ST_BIND(symbolTable[name]->definition.st_info) == STB_GLOBAL && symbolTable[name]->definition.st_shndx == SHN_UNDEF);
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
            // A symbol may be globally referenced and weakly defined, in that case it should be readjusted as weak
            if (symDef->weakDef) {
                symDef->definition.st_info = ELF64_ST_INFO(STB_WEAK, ELF64_ST_TYPE(symDef->definition.st_info));
            }
            std::shared_ptr<OutputSection> outSectPtr;
            // The weak ptr should not be expired since all output sections are held onto until the end
            assert((outSectPtr = symDef->section->outSectPtr.lock()) && "ERROR: failed to access output section while adjusting symbols");
            symDef->definition.st_shndx = outSectPtr->outSectIndex;

            assert((outputShdrs.contains(outSectPtr->outSectName)) && "ERROR: A section referenced by a symbol is missing in output");
            // TODO what if merged
            if (!symDef->section->mergeRecords.empty()) {
                // Due to merging, symbol location may not be as expected
                std::cout << "adjusting merged" << std::endl;
                // auto recordKey{symDef->definition.st_value - symDef->definition.st_value % symDef->section->sectionHdr.sh_entsize};
                assert(symDef->section->mergeRecords.contains(symDef->definition.st_value));
                symDef->definition.st_value = symDef->section->mergeRecords[symDef->definition.st_value];
                // symDef->definition.st_value = symDef->section->mergeRecords[recordKey] + symDef->definition.st_value % symDef->section->sectionHdr.sh_entsize + outputShdrs[outSectPtr->outSectName].sh_addr;
            } else {
                symDef->definition.st_value += symDef->section->inSectOffset + outputShdrs[outSectPtr->outSectName].sh_addr;
            }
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
std::shared_ptr<SymbolDef>& GlobalSymbolTable::operator[](std::string& name)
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