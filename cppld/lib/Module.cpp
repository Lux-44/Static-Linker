#include "lib/Module.hpp"
#include <cstring>
#include <sys/mman.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
size_t getStringLength(char* strtab, size_t index)
/// Returns the length of a null-terminated string within the string table
{
    size_t length{0};
    while (strtab[index + length] != '\0') {
        ++length;
    }
    return length;
}
//---------------------------------------------------------------------------
/// Implementation of Module
//---------------------------------------------------------------------------
Module::Module(std::string_view fileName, const FDWrapper& file, SymbolTable& globSymTable) : mapSize(file.size), fileName(fileName) {
    (void) globSymTable;

    // Map the whole file
    map = (mmap(nullptr, mapSize, PROT_READ, MAP_PRIVATE, file.fd, 0));
    if (map == MAP_FAILED) {
        // TODO error state
        return;
    }
    // This cast is okay because map is aligned
    Elf64_Ehdr* header = static_cast<Elf64_Ehdr*>(map);
    if (header->e_type != ET_REL || header->e_shoff == 0 || header->e_shstrndx == SHN_UNDEF) {
        // TODO error state
        return;
    }

    // Allocate memory for the section header table since it may not be aligned correctly
    auto shdrTableSize{header->e_shentsize * header->e_shnum};
    Elf64_Shdr* shdrTable{reinterpret_cast<Elf64_Shdr*>(std::malloc(shdrTableSize))};
    std::memcpy(shdrTable, static_cast<unsigned char*>(map) + header->e_shoff, shdrTableSize);

    // The string table that holds the names of the sections, alignment irrelevant
    char* shStrTab = static_cast<char*>(map) + shdrTable[header->e_shstrndx].sh_offset;

    // Get pointers to relevant sections
    for (size_t i{0}; i < header->e_shnum; ++i) {
        if (auto length{getStringLength(shStrTab, shdrTable[i].sh_name)}; length != 0) {
            sectionTable.emplace(std::string{shStrTab + shdrTable[i].sh_name, length}, Section{});
        }
        if (shdrTable[i].sh_type == SHT_SYMTAB) {
            /*
            symtab = reinterpret_cast<Elf64_Sym*>(static_cast<unsigned char*>(map) + sections[i].sh_offset);
            symStrTab = static_cast<char*>(map) + sections[sections[i].sh_link].sh_offset;
            symtabHdr = sections + i;*/
        }
    }

    free(shdrTable);
}
//---------------------------------------------------------------------------
Module::~Module() {
    if (map != MAP_FAILED) {
        munmap(map, mapSize);
    }
}
//---------------------------------------------------------------------------
void Module::processSymTab(Elf64_Shdr* symtabHdr, Elf64_Sym* symTab, char* symStrTab, SymbolTable& globSymTable) {
    // Scan local symbols for illegal shndx
    for (size_t j{0}; j < symtabHdr->sh_info; ++j) {
        if (symTab[j].st_shndx == SHN_UNDEF || symTab[j].st_shndx == SHN_COMMON || symTab[j].st_shndx == SHN_XINDEX) {
            // TODO here be error
        }
    }

    for (size_t j{symtabHdr->sh_info}; j < (symtabHdr->sh_size / symtabHdr->sh_entsize); ++j) {
        // ignore symbols without name
        if (auto length{getStringLength(symStrTab, symTab[j].st_name)}; length != 0) {
            // Scan symbols for illegal shndx
            if (symTab[j].st_shndx == SHN_COMMON || symTab[j].st_shndx == SHN_XINDEX) {
                // TODO here be error
            }
            // Fetch the symbol name, to be used as identifiere in resolution
            auto symName = std::string{symStrTab + symTab[j].st_name, length};

            // symDef may or may not be newly created
            auto& symDef = globSymTable.lookupSymbol(symName);

            if (globSymTable.addSymbol(symDef, symTab[j])) {
                SymbolTable::SymbolRef symRef{symDef};
                symTableFile.push_back(std::move(symRef));
            } else {
                // TODO here be error
            }
        }
    }
}
//---------------------------------------------------------------------------
} // namespace cppld