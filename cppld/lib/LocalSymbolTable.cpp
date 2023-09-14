#include "lib/LocalSymbolTable.hpp"
#include "lib/OutputSection.hpp"
#include <cassert>
#include <iostream>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
std::shared_ptr<SymbolDef> LocalSymbolTable::addSymbol(const std::string& name, Elf64_Sym& symbol, std::shared_ptr<InputSection>& section)
// Adds a symbol, returns a shared pointer to the SymbolDef
{
    auto symbolDef{std::make_shared<SymbolDef>(symbol, section)};
    symbolTable.emplace_back(LocalSymEntry{name, symbolDef});
    return symbolDef;
}
//---------------------------------------------------------------------------
size_t LocalSymbolTable::getSymTabSize()
/// Returns the size of the symbol table in byte (missing first null entry)
{
    return symbolTable.size() * sizeof(Elf64_Sym);
}
//---------------------------------------------------------------------------
size_t LocalSymbolTable::getNumber()
// Returns the number of symbols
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
        size += it.name.size();
    }
    return size;
}
//---------------------------------------------------------------------------
void LocalSymbolTable::adjustSymbols(const std::string& gotSectName, std::unordered_map<std::string, Elf64_Shdr>& outputShdrs, const std::string& gotSymName)
// Iterate over the symbol table and adjust values and shndxs
{
    for (auto& it : symbolTable) {
        auto& symDef{it.symDef};

        if (symDef->section) {
            std::shared_ptr<OutputSection> outSectPtr;
            // The weak ptr should not be expired since all output sections are held onto until the end
            assert((outSectPtr = symDef->section->outSectPtr.lock()) && "ERROR: failed to access output section while adjusting symbols");
            symDef->definition.st_shndx = outSectPtr->outSectIndex;

            assert((outputShdrs.contains(outSectPtr->outSectName)) && "ERROR: A section referenced by a symbol is missing in output");
            if (!symDef->section->mergeRecords.empty()) {
                std::cout << "adjusting merged" << std::endl;
                // auto recordKey{symDef->definition.st_value - symDef->definition.st_value % symDef->section->sectionHdr.sh_entsize};
                assert(symDef->section->mergeRecords.contains(symDef->definition.st_value));
                symDef->definition.st_value = symDef->section->mergeRecords[symDef->definition.st_value];
                //symDef->definition.st_value = symDef->section->mergeRecords[recordKey] + symDef->definition.st_value % symDef->section->sectionHdr.sh_entsize + outputShdrs[outSectPtr->outSectName].sh_addr;
            } else {
                symDef->definition.st_value += symDef->section->inSectOffset + outputShdrs[outSectPtr->outSectName].sh_addr;
            }
        } else {
            if (it.name == gotSymName) {
                // The symbol is supposed to be linked to the .got
                assert((outputShdrs.contains(gotSectName)) && "ERROR: A symbol _GLOBAL_OFFSET_TABLE_ exists, but no .got section has been generated");
                std::cout << "Adjusting got sym" << std::endl;
                symDef->definition.st_value = outputShdrs[gotSectName].sh_addr;
                // std::cout << "gave got the addr " << std::hex << outputShdrs[".got"].sh_addr << std::endl;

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
        auto& symDef{it.symDef};
        symDef->definition.st_name = strtab.size();

        for (auto& ch : it.name) {
            strtab.push_back(ch);
        }
        strtab.push_back('\0');

        write(outFile.fd, &symDef->definition, sizeof(Elf64_Sym));
    }
}
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
