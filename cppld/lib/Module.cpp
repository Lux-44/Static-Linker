#include "lib/Module.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <sys/mman.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
size_t getStringLength(char* strtab, size_t index)
/// Returns the length of a null-terminated string (wtithout null terminal) within the string table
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
Module::Module(const FDWrapper& file) : mapSize(file.size), symTabHdr(Elf64_Shdr{0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0})
// Performs a mapping of the file content and verifies the validity of header attributes, throws an std::runtime_error if this fails
{
    // Map the whole file
    map = (mmap(nullptr, mapSize, PROT_READ, MAP_PRIVATE, file.fd, 0));
    if (map == MAP_FAILED) {
        throw std::runtime_error("ERROR: mapping of input file failed");
    }
    // This cast is okay because map is aligned
    Elf64_Ehdr* header = static_cast<Elf64_Ehdr*>(map);

    // Check for invalid header attributes
    if (header->e_type != ET_REL || header->e_shoff == 0 || header->e_shstrndx == SHN_UNDEF) {
        throw std::runtime_error("ERROR: input file has invalid attributes");
    }
}
//---------------------------------------------------------------------------
Module::~Module()
// Unmaps the mapping
{
    std::cout << "haaaii " << std::endl;

    if (map != MAP_FAILED) {
        munmap(map, mapSize);
    }
}
//---------------------------------------------------------------------------
bool Module::processSectionHdrTab(OutputManager& outputManager)
// Processes the section header table and extracts individual sections
{
    std::unordered_set<size_t> supportedTypes{SHT_PROGBITS, SHT_NOTE, SHT_NOBITS, SHT_INIT_ARRAY, SHT_FINI_ARRAY, SHT_PREINIT_ARRAY};

    Elf64_Ehdr* header = static_cast<Elf64_Ehdr*>(map);

    // Allocate memory for the section header table since it may not be aligned correctly
    size_t shdrTableSize{static_cast<size_t>(header->e_shentsize * header->e_shnum)};
    TempMemory<Elf64_Shdr> shdrTable{shdrTableSize};

    shdrTable.copyInto(static_cast<unsigned char*>(map) + header->e_shoff, shdrTableSize);

    // The string table that holds the names of the sections, alignment irrelevant
    char* shStrTab = static_cast<char*>(map) + shdrTable[header->e_shstrndx].sh_offset;

    // Get pointers to relevant sections
    for (size_t i{0}; i < header->e_shnum; ++i) {
        // ignore sections without a name or with type SHT_NULL or SHT_STRTAB

        if (auto length{getStringLength(shStrTab, shdrTable[i].sh_name)}; length != 0 && shdrTable[i].sh_type != SHT_NULL && shdrTable[i].sh_type != SHT_STRTAB) {
            if (supportedTypes.contains(shdrTable[i].sh_type)) {
                // Give the section a pointer to its module
                auto section{std::make_shared<InputSection>(shdrTable[i], shared_from_this())};
                sections.emplace(i, section);
                if (!outputManager.sectionTable.sortInputSection(section, std::string_view{shStrTab + shdrTable[i].sh_name, length})) {
                    // TODO error state
                    std::cerr << "ERROR: section could not be processed" << std::endl;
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
                // Invalid or unrecognized type results in an error
                // TODO error state
                std::cerr << "ERROR: invalid or unrecognized section type" << std::endl;
                return false;
            }
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::processSymTab(OutputManager& outputManager)
// Attempts to process the symbol table, calls functions calls functions which may throw an std::runtime_error
{
    if (symTabHdr.sh_type == SHT_NULL) {
        return false;
    }

    // Get the string table, no extra memory allocation needed
    char* strTab = static_cast<char*>(map) + strTabHdr.sh_offset;

    // Allocate properly aligned memory for the symbol table
    TempMemory<Elf64_Sym> symTab{symTabHdr.sh_size};

    symTab.copyInto(static_cast<unsigned char*>(map) + symTabHdr.sh_offset, symTabHdr.sh_size);

    return processLocalSyms(outputManager, strTab, symTab) &&
        processGlobalSyms(outputManager, strTab, symTab);
}
//---------------------------------------------------------------------------
bool Module::processLocalSyms(OutputManager& outputManager, char* strTab, TempMemory<Elf64_Sym>& symTab)
// Processes the local symbols
{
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
bool Module::processGlobalSyms(OutputManager& outputManager, char* strTab, TempMemory<Elf64_Sym>& symTab)
// Processes the weak and global symbols
{
    /// TODO give names of symbols to relocations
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
bool Module::scanRelocations(OutputManager& outputManager)
// Scans relocations for undefined symbols and determines needed GOT entries, calls functions which may throw an std::runtime_error
{
    for (auto& sectionHdr : relocSections) {
        if (!processRelocationSection(outputManager, sectionHdr)) {
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::processRelocationSection(OutputManager& outputManager, Elf64_Shdr& sectionHdr)
// Extracts the individual relocations from memory and stores them in the corresponding input section
{
    /// Supported relocation types (without GOT relocations)
    std::unordered_set<size_t> supportedRelocs{R_X86_64_64, R_X86_64_PC32, R_X86_64_PLT32, R_X86_64_32, R_X86_64_32S};

    // Allocate memory
    TempMemory<Elf64_Rela> relocMemory{sectionHdr.sh_size};
    relocMemory.copyInto(static_cast<unsigned char*>(map) + sectionHdr.sh_offset, sectionHdr.sh_size);

    for (size_t i{0}; i < (sectionHdr.sh_size / sectionHdr.sh_entsize); ++i) {
        if (ELF64_R_TYPE(relocMemory[i].r_info) == R_X86_64_REX_GOTPCRELX || ELF64_R_TYPE(relocMemory[i].r_info) == R_X86_64_GOTPCRELX) {
            // Push back mapping of relocation to got index
            std::cout << "hi I found a got reloc" << std::endl;

            outputManager.sectionTable.globOffTable.gotIndex[outputManager.sectionTable.globOffTable.got.size()] = relocMemory[i];
            // Increase got size
            outputManager.sectionTable.globOffTable.got.push_back(0);
        } else if (supportedRelocs.contains(ELF64_R_TYPE(relocMemory[i].r_info))) {
            std::string& symName{symbolNames[ELF64_R_SYM(relocMemory[i].r_info)]};
            if (outputManager.globSymTable.contains(symName)) {
                if (ELF64_ST_BIND(outputManager.globSymTable[symName]->definition.st_info) == STB_GLOBAL && outputManager.globSymTable[symName]->definition.st_shndx == SHN_UNDEF) {
                    // TODO here be error, undef but ref global sym
                    std::cerr << "ERROR: undefined but referenced global symbol " << symName << std::endl;
                    return false;
                }
            }
        } else {
            std::cerr << "ERROR: unsupported relocation type " << ELF64_R_TYPE(relocMemory[i].r_info) << std::endl;
            return false;
        }
        // Determine appropriate section
        sections[sectionHdr.sh_info]->relocations.push_back(relocMemory[i]);
    }
    return true;
}
//---------------------------------------------------------------------------
} // namespace cppld
