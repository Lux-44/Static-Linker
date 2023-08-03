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
Module::Module(std::string_view fileName, const FDWrapper& file, OutputInfo& outputInfo) : mapSize(file.size), fileName(fileName) {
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
        // ignore sections without a name or with type SHT_NULL
        if (auto length{getStringLength(shStrTab, shdrTable[i].sh_name)}; length != 0 && shdrTable[i].sh_type != SHT_NULL) {
            if (auto find{mergeTypes.find(shdrTable[i].sh_type)}; find != mergeTypes.end()) {
                Section section{shdrTable[i], std::string{shStrTab + shdrTable[i].sh_name, length}};
                if (outputInfo.sortSection(section)) {
                    sectionTable.emplace(i, section);
                } else {
                    // TODO error state
                    free(shdrTable);
                    return;
                }
            } else if (shdrTable[i].sh_type == SHT_SYMTAB) {
                // Check if stored symtab empty
                if (symTabHdr.sh_type == SHT_NULL) {
                    symTabHdr = shdrTable[i];
                    strTabHdr = shdrTable[shdrTable[i].sh_link];
                } else {
                    // More than one symbol table per file is not allowed
                    // TODO error state
                    free(shdrTable);
                    return;
                }

            } else if (shdrTable[i].sh_type == SHT_REL || shdrTable[i].sh_type == SHT_RELA) {
                relocations.push_back(std::move(shdrTable[i]));
            } else {
                /// Invalid or unrecognized type results in an error
                // TODO error state
                free(shdrTable);
                return;
            }
        }
    }
    // The memory of the section header table is no longer needed
    free(shdrTable);
}
//---------------------------------------------------------------------------
Module::~Module() {
    if (map != MAP_FAILED) {
        munmap(map, mapSize);
    }
}
//---------------------------------------------------------------------------
bool Module::processSymTab(SymbolTable& globSymTable)
// Attempts to process the symbol table, returns false in case of an error
{
    if (symTabHdr.sh_type == SHT_NULL) {
        return false;
    }
    // Get the string table
    auto strTab = static_cast<char*>(map) + strTabHdr.sh_offset;

    // Allocate properly aligned memory for the symbol table
    Elf64_Sym* symTab{reinterpret_cast<Elf64_Sym*>(std::malloc(symTabHdr.sh_size))};
    std::memcpy(symTab, static_cast<unsigned char*>(map) + symTabHdr.sh_offset, symTabHdr.sh_size);

    // Scan local symbols for illegal shndx
    for (size_t j{0}; j < symTabHdr.sh_info; ++j) {
        if (symTab[j].st_shndx == SHN_UNDEF || symTab[j].st_shndx == SHN_COMMON || symTab[j].st_shndx == SHN_XINDEX) {
            // TODO here be error
            free(symTab);
            return false;
        }
    }

    for (size_t j{symTabHdr.sh_info}; j < (symTabHdr.sh_size / symTabHdr.sh_entsize); ++j) {
        // ignore symbols without name
        if (auto length{getStringLength(strTab, symTab[j].st_name)}; length != 0) {
            // Scan symbols for illegal shndx
            if (symTab[j].st_shndx == SHN_COMMON || symTab[j].st_shndx == SHN_XINDEX) {
                // TODO here be error
                free(symTab);
                return false;
            }
            // Fetch the symbol name, to be used as identifiere in resolution
            auto symName = std::string{strTab + symTab[j].st_name, length};

            // symDef may or may not be newly created
            auto& symDef = globSymTable.lookupSymbol(symName);

            if (globSymTable.addSymbol(symDef, symTab[j])) {
                SymbolTable::SymbolRef symRef{symDef};
                symTableFile.push_back(std::move(symRef));
            } else {
                // TODO here be error
                free(symTab);
                return false;
            }
        }
    }
    free(symTab);
    return true;
}
//---------------------------------------------------------------------------
const std::unordered_set<size_t> Module::mergeTypes{SHT_PROGBITS, SHT_NOTE, SHT_NOBITS, SHT_INIT_ARRAY, SHT_FINI_ARRAY, SHT_PREINIT_ARRAY};
//---------------------------------------------------------------------------
} // namespace cppld