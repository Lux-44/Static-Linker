#include "lib/Module.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <sys/mman.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace { // Helper functions
//---------------------------------------------------------------------------
size_t getStringLength(const char* strtab, size_t index)
/// Returns the length of a null-terminated string (wtithout null terminal) within the string table
{
    size_t length{0};
    while (strtab[index + length] != '\0') {
        ++length;
    }
    return length;
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
/// Implementation of Module
//---------------------------------------------------------------------------
void Module::initSymTab() {
    // Allocate properly aligned memory for the symbol table
    symTab = TempMemory<Elf64_Sym>{symTabHdr.sh_size};
    symTab.copyInto(getRawAccess() + symTabHdr.sh_offset, symTabHdr.sh_size);
}
//---------------------------------------------------------------------------
bool Module::processLocalSyms(OutputManager& outputManager)
// Processes the local symbols
{
    // Get the string table, no extra memory allocation neededs
    const char* strTab = getRawAccess() + strTabHdr.sh_offset;

    for (size_t i{0}; i < symTabHdr.sh_info; ++i) {
        assert(ELF64_ST_BIND(symTab[i].st_info) == STB_LOCAL);

        // Ignore symbols without name
        if (auto length{getStringLength(strTab, symTab[i].st_name)}; length != 0) {
            // Scan for illegal shndx
            if (symTab[i].st_shndx == SHN_UNDEF || symTab[i].st_shndx == SHN_COMMON || symTab[i].st_shndx == SHN_XINDEX) {
                // TODO here be error
                std::cerr << "ERROR: illegal value " << symTab[i].st_shndx << " for shndx in local symbol" << std::endl;
                return false;
            }
            // Scan for unsupported symbol types
            if (ELF64_ST_TYPE(symTab[i].st_info) == STT_GNU_IFUNC) {
                // TODO here be error
                std::cerr << "ERROR: STT_GNU_IFUNC is unsupported" << std::endl;
                return false;
            }

            auto symName = std::string{strTab + symTab[i].st_name, length};
            auto sectPtr{sections.contains(symTab[i].st_shndx) ? sections[symTab[i].st_shndx] : std::shared_ptr<InputSection>()};
            symbolRefs.emplace(symName, outputManager.locSymTable.addSymbol(symName, symTab[i], sectPtr));
            symbolNames.emplace(i, symName);
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::processGlobalSyms(OutputManager& outputManager)
// Processes the weak and global symbols
{
    // Get the string table, no extra memory allocation neededs
    const char* strTab = getRawAccess() + strTabHdr.sh_offset;

    assert(symTabHdr.sh_entsize != 0);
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
            // Fetch the symbol name, to be used as identifier in resolution
            auto symName = std::string{strTab + symTab[i].st_name, length};

            // Needs pointer to its section, empty signifies lost section
            auto sectPtr{sections.contains(symTab[i].st_shndx) ? sections[symTab[i].st_shndx] : std::shared_ptr<InputSection>()};
            symbolRefs.emplace(symName, outputManager.globSymTable.addSymbol(symName, symTab[i], sectPtr));
            symbolNames.emplace(i, symName);
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::processRelocationSection(OutputManager& outputManager, Elf64_Shdr& sectionHdr)
// Extracts the individual relocations from memory and stores them in the corresponding input section
{
    /// Supported relocation types
    std::unordered_set<size_t> supportedRelocs{R_X86_64_64, R_X86_64_PC32, R_X86_64_PLT32, R_X86_64_32, R_X86_64_32S};
    /// Supported GOT relocation types
    std::unordered_set<size_t> supportedGOTRelocs{R_X86_64_REX_GOTPCRELX, R_X86_64_GOTPCRELX, R_X86_64_GOTPCREL};

    // Allocate memory
    TempMemory<Elf64_Rela> relocMemory{sectionHdr.sh_size};
    relocMemory.copyInto(getRawAccess() + sectionHdr.sh_offset, sectionHdr.sh_size);

    assert(sectionHdr.sh_entsize != 0);
    for (size_t i{0}; i < (sectionHdr.sh_size / sectionHdr.sh_entsize); ++i) {
        if (supportedGOTRelocs.contains(ELF64_R_TYPE(relocMemory[i].r_info))) {
            // Push back mapping of relocation to got index
            outputManager.sectionTable.globOffTable.gotIndex[outputManager.sectionTable.globOffTable.got.size()] = relocMemory[i];
            // Increase got size
            outputManager.sectionTable.globOffTable.got.push_back(0);
        } else if (supportedRelocs.contains(ELF64_R_TYPE(relocMemory[i].r_info))) {
            std::string& symName{symbolNames[ELF64_R_SYM(relocMemory[i].r_info)]};
            if (outputManager.globSymTable.contains(symName)) {
                if (ELF64_ST_BIND(outputManager.globSymTable[symName]->definition.st_info) == STB_GLOBAL && outputManager.globSymTable[symName]->definition.st_shndx == SHN_UNDEF) {
                    std::cerr << "ERROR: undefined but referenced global symbol " << symName << std::endl;
                    return false;
                }
            } else {
                //TODO corrupted file
            }
        } else {
            std::cerr << "ERROR: unsupported relocation type " << std::hex << ELF64_R_TYPE(relocMemory[i].r_info) << std::endl;
            return false;
        }
        // Determine appropriate section
        sections[sectionHdr.sh_info]->relocations.push_back(relocMemory[i]);
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::processShdrTab(OutputManager& outputManager)
// Processes the section header table and extracts individual sections
{
    std::unordered_set<size_t> supportedTypes{SHT_PROGBITS, SHT_NOTE, SHT_NOBITS, SHT_INIT_ARRAY, SHT_FINI_ARRAY, SHT_PREINIT_ARRAY};

    const Elf64_Ehdr* header = reinterpret_cast<const Elf64_Ehdr*>(getRawAccess());

    // Allocate memory for the section header table since it may not be aligned correctly
    size_t shdrTableSize{static_cast<size_t>(header->e_shentsize * header->e_shnum)};
    TempMemory<Elf64_Shdr> shdrTable{shdrTableSize};

    shdrTable.copyInto(getRawAccess() + header->e_shoff, shdrTableSize);

    // The string table that holds the names of the sections, alignment irrelevant
    const char* shStrTab = getRawAccess() + shdrTable[header->e_shstrndx].sh_offset;

    // Get pointers to relevant sections
    for (size_t i{0}; i < header->e_shnum; ++i) {
        // ignore sections without a name or with type SHT_NULL, SHT_GROUP, or SHT_STRTAB
        if (auto length{getStringLength(shStrTab, shdrTable[i].sh_name)}; length != 0 && shdrTable[i].sh_type != SHT_NULL && shdrTable[i].sh_type != SHT_GROUP && shdrTable[i].sh_type != SHT_STRTAB) {
            if (supportedTypes.contains(shdrTable[i].sh_type)) {
                // Give the section a pointer to its module
                auto section{std::make_shared<InputSection>(shdrTable[i], shared_from_this())};
                sections.emplace(i, section);
                if (!outputManager.sectionTable.sortInputSection(section, std::string_view{shStrTab + shdrTable[i].sh_name, length})) {
                    std::cerr << "ERROR: section could not be processed" << std::endl;
                    return false;
                }
            } else if (shdrTable[i].sh_type == SHT_SYMTAB) {
                // Check if symtab stored already
                if (symTabHdr.sh_type == SHT_NULL) {
                    symTabHdr = shdrTable[i];
                    strTabHdr = shdrTable[shdrTable[i].sh_link];
                    initSymTab();
                } else {
                    // More than one symbol table per file is not allowed
                    std::cerr << "ERROR: multiple symbol tables in one file" << std::endl;
                    return false;
                }
                // SHT_REL should not be included
            } else if (shdrTable[i].sh_type == SHT_RELA) {
                relocSections.emplace_back(shdrTable[i]);

            } else {
                // Invalid or unrecognized type results in an error
                std::cerr << "ERROR: invalid or unrecognized section type, type is " << shdrTable[i].sh_type << std::endl;
                return false;
            }
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::processSymTab(OutputManager& outputManager)
// Attempts to process the symbol table
{
    return processLocalSyms(outputManager) &&
        processGlobalSyms(outputManager);
}
//---------------------------------------------------------------------------
bool Module::scanRelocations(OutputManager& outputManager)
// Scans relocations for undefined symbols and determines needed GOT entries
{
    for (auto& sectionHdr : relocSections) {
        if (!processRelocationSection(outputManager, sectionHdr)) {
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
/// Implementation of ObjectModule
//---------------------------------------------------------------------------
const char* ObjectModule::getRawAccess() {
    return mapping->getRawAccess();
}
//---------------------------------------------------------------------------
/// Implementation of ArchiveModule
//---------------------------------------------------------------------------
bool ArchiveModule::scanArModule(OutputManager& outputManager)
// Scans all the global definitions this module provides, returns true iff it is to be linked
{
    const char* strTab = getRawAccess() + strTabHdr.sh_offset;
    assert(symTabHdr.sh_entsize != 0);
    for (size_t i{symTabHdr.sh_info}; i < (symTabHdr.sh_size / symTabHdr.sh_entsize); ++i) {
        // ignore symbols without name
        if (auto length{getStringLength(strTab, symTab[i].st_name)}; length != 0) {
            if (std::string{strTab + symTab[i].st_name, length} == "__init_tls") {
                std::cout << "oh haiiiiiii a fresh __init_tls" << std::endl;
            }
            if (symTab[i].st_shndx != SHN_UNDEF && outputManager.globSymTable.isGlobalUndef(std::string{strTab + symTab[i].st_name, length})) {
                return true;
            }
        }
    }
    return false;
}
//---------------------------------------------------------------------------
const char* ArchiveModule::getRawAccess() {
    return memory.getRawAccess();
}
//---------------------------------------------------------------------------
} // namespace cppld
