#include "lib/Module.hpp"
#include <cstring>
#include <iostream>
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
Module::Module(const FDWrapper& file) : mapSize(file.size) {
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
}
//---------------------------------------------------------------------------
Module::~Module() {
    if (map != MAP_FAILED) {
        munmap(map, mapSize);
    }
}
//---------------------------------------------------------------------------
bool Module::processSectionHdrTab(OutputInfo& outputInfo) {
    Elf64_Ehdr* header = static_cast<Elf64_Ehdr*>(map);

    // Allocate memory for the section header table since it may not be aligned correctly
    size_t shdrTableSize{static_cast<size_t>(header->e_shentsize * header->e_shnum)};
    TempMemory<Elf64_Shdr> shdrTable{shdrTableSize};
    if (errno == ENOMEM) {
        // TODO error state
        std::cerr << "ERROR: section header table could not be processed" << std::endl;
        return false;
    }
    shdrTable.memCopy(static_cast<unsigned char*>(map) + header->e_shoff, shdrTableSize);

    // The string table that holds the names of the sections, alignment irrelevant
    char* shStrTab = static_cast<char*>(map) + shdrTable[header->e_shstrndx].sh_offset;

    // Get pointers to relevant sections
    for (size_t i{0}; i < header->e_shnum; ++i) {
        // ignore sections without a name or with type SHT_NULL
        if (auto length{getStringLength(shStrTab, shdrTable[i].sh_name)}; length != 0 && shdrTable[i].sh_type != SHT_NULL) {
            if (mergeTypes.contains(shdrTable[i].sh_type)) {
                Section section{shdrTable[i]};
                if (outputInfo.sectionTable.tryInsertSection(section, std::string_view{shStrTab + shdrTable[i].sh_name, length})) {
                    sections.emplace(i, std::make_shared<Section>(section));
                } else {
                    // TODO error state
                    std::cerr << "ERROR: symbol could not be processed" << std::endl;
                    return false;
                }
            } else if (shdrTable[i].sh_type == SHT_SYMTAB) {
                // Check if stored symtab empty
                if (symTabHdr.sh_type == SHT_NULL) {
                    symTabHdr = shdrTable[i];
                    strTabHdr = shdrTable[shdrTable[i].sh_link];
                } else {
                    // More than one symbol table per file is not allowed
                    // TODO error state
                    std::cerr << "ERROR: multiple symbol tables in one file" << std::endl;
                    return false;
                }
                // SHT_REL should not be included
            } else if (shdrTable[i].sh_type == SHT_RELA) {
                relocSections.emplace_back(shdrTable[i]);
            } else {
                /// Invalid or unrecognized type results in an error
                // TODO error state
                std::cerr << "ERROR: invalid or unrecognized section type" << std::endl;
                return false;
            }
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::processSymTab(OutputInfo& outputInfo)
// Attempts to process the symbol table, returns false in case of an error
{
    if (symTabHdr.sh_type == SHT_NULL) {
        return false;
    }
    // Get the string table, no extra memory allocation needed
    auto strTab = static_cast<char*>(map) + strTabHdr.sh_offset;

    // Allocate properly aligned memory for the symbol table
    TempMemory<Elf64_Sym> symTab{symTabHdr.sh_size};
    if (errno == ENOMEM) {
        // TODO error state
        std::cerr << "ERROR: symbol table could not be processed" << std::endl;
        return false;
    }
    symTab.memCopy(static_cast<unsigned char*>(map) + symTabHdr.sh_offset, symTabHdr.sh_size);

    return processLocalSyms(outputInfo, strTab, symTab) &&
        processGlobalSyms(outputInfo, strTab, symTab);
}
//---------------------------------------------------------------------------
bool Module::processLocalSyms(OutputInfo& outputInfo, char* strTab, TempMemory<Elf64_Sym>& symTab)
// Processes the local symbols
{
    for (size_t i{0}; i < symTabHdr.sh_info; ++i) {
        // Scan local symbols for illegal shndx
        if (symTab[i].st_shndx == SHN_UNDEF || symTab[i].st_shndx == SHN_COMMON || symTab[i].st_shndx == SHN_XINDEX) {
            // TODO here be error
            std::cerr << "ERROR: illegal value for shndx in local symbol" << std::endl;
            return false;
        }
        // Scan for unsupported symbol types
        if (ELF64_ST_TYPE(symTab[i].st_info) == STT_GNU_IFUNC) {
            // TODO here be error
            std::cerr << "ERROR: STT_GNU_IFUNC is unsupported" << std::endl;
            return false;
        }
        if (auto length{getStringLength(strTab, symTab[i].st_name)}; length != 0) {
            // ignore symbols without name
            auto symName = std::string{strTab + symTab[i].st_name, length};
            auto sectPtr{sections.contains(symTab[i].st_shndx) ? sections[symTab[i].st_shndx] : std::shared_ptr<Section>()};
            outputInfo.locSymTable.addSymbol(symName, symTab[i], sectPtr);
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::processGlobalSyms(OutputInfo& outputInfo, char* strTab, TempMemory<Elf64_Sym>& symTab)
// Processes the weak and global symbols
{
    for (size_t i{symTabHdr.sh_info}; i < (symTabHdr.sh_size / symTabHdr.sh_entsize); ++i) {
        // ignore symbols without name
        if (auto length{getStringLength(strTab, symTab[i].st_name)}; length != 0) {
            // Scan symbols for illegal shndx
            if (symTab[i].st_shndx == SHN_COMMON || symTab[i].st_shndx == SHN_XINDEX) {
                // TODO here be error
                std::cerr << "ERROR: illegal value for shndx in global / weak symbol" << std::endl;
                return false;
            }
            if (ELF64_ST_TYPE(symTab[i].st_info) == STT_GNU_IFUNC) {
                // TODO here be error
                std::cerr << "ERROR: STT_GNU_IFUNC is unsupported" << std::endl;
                return false;
            }
            // Fetch the symbol name, to be used as identifiere in resolution
            auto symName = std::string{strTab + symTab[i].st_name, length};

            // Needs pointer to its section, empty signifies lost section
            auto sectPtr{sections.contains(symTab[i].st_shndx) ? sections[symTab[i].st_shndx] : std::shared_ptr<Section>()};

            if (!outputInfo.globSymTable.addSymbol(symName, symTab[i], sectPtr)) {
                // TODO here be error
                std::cerr << "ERROR: symbol could not be added to symbol table" << std::endl;
                return false;
            }
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::scanRelocations(OutputInfo& outputInfo)
// Scans relocations for undefined symbols and determines needed GOT entries
{
    for (auto& relocSection : relocSections) {
        // Allocate memory
        TempMemory<Elf64_Rela> relocMemory{relocSection.sectionHdr.sh_size};
        if (errno == ENOMEM) {
            // TODO error state
            std::cerr << "ERROR: relocation section could not be processed" << std::endl;
            return false;
        }
        relocMemory.memCopy(static_cast<unsigned char*>(map) + relocSection.sectionHdr.sh_offset, relocSection.sectionHdr.sh_size);
        relocSection.processRelocationSection(outputInfo, relocMemory);
    }
    return true;
}
//---------------------------------------------------------------------------
const std::unordered_set<size_t> Module::mergeTypes{SHT_PROGBITS, SHT_NOTE, SHT_NOBITS, SHT_INIT_ARRAY, SHT_FINI_ARRAY, SHT_PREINIT_ARRAY};
//---------------------------------------------------------------------------
} // namespace cppld
