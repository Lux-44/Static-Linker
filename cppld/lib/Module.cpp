#include "lib/Module.hpp"
#include <cassert>
#include <iostream>
#include <unordered_set>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace { // Helper functions
//---------------------------------------------------------------------------
size_t getStringLength(const char* strTab, Elf64_Word index, Elf64_Xword strTabLen)
/// Returns the length of a null-terminated string (wtithout null terminal) within the string table
{
    size_t length{0};
    while ((index + length) < strTabLen && strTab[index + length] != 0) {
        ++length;
    }
    return length;
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
/// Implementation of Module
//---------------------------------------------------------------------------
bool Module::extractShdrTabSymTab()
// Copy section header table and symbol table for later use
{
    const Elf64_Ehdr* header{reinterpret_cast<const Elf64_Ehdr*>(getRawAccess())};
    // Allocate memory for the section header table since it may not be aligned correctly
    size_t shdrTabSize{static_cast<size_t>(header->e_shentsize * header->e_shnum)};
    if (header->e_shoff + shdrTabSize > getSize()) {
        std::cerr << "ERROR: unable to extract a section header table of size " << shdrTabSize << " at offset " << header->e_shoff << " from file with size " << getSize() << std::endl;
        return false;
    }
    shdrTab = TempMemory<Elf64_Shdr>{shdrTabSize};
    shdrTab.copyInto(getRawAccess() + header->e_shoff, shdrTabSize);

    // Get the first symbol table found, if a file has more than one (illegal), it will be ignored
    for (size_t i{0}; i < header->e_shnum; ++i) {
        if (shdrTab[i].sh_type == SHT_SYMTAB) {
            symTabHdr = shdrTab[i];
            if (shdrTab[i].sh_link >= header->e_shnum) {
                std::cerr << "ERROR: unable to extract a sring table with index " << shdrTab[i].sh_link << " from file with " << header->e_shnum << " section headers" << std::endl;
                return false;
            }
            strTabHdr = shdrTab[shdrTab[i].sh_link];
            if (symTabHdr.sh_offset + symTabHdr.sh_size > getSize()) {
                std::cerr << "ERROR: unable to extract a symbol table of size " << symTabHdr.sh_size << " at offset " << symTabHdr.sh_offset << " from file with size " << getSize() << std::endl;
                return false;
            }
            // Allocate properly aligned memory for the symbol table
            symTab = TempMemory<Elf64_Sym>{symTabHdr.sh_size};
            symTab.copyInto(getRawAccess() + symTabHdr.sh_offset, symTabHdr.sh_size);
            return true;
        }
    }
    return false;
}
//---------------------------------------------------------------------------
bool Module::processLocalSyms(OutputManager& outputManager)
// Processes the local symbols
{
    // May need access to the sections header table in case of a section symbol
    const Elf64_Ehdr* header{reinterpret_cast<const Elf64_Ehdr*>(getRawAccess())};
    if (header->e_shstrndx >= header->e_shnum) {
        std::cerr << "ERROR: could not obtain section header string table, its index " << header->e_shstrndx << " is invalid in file with " << header->e_shnum << " section headers" << std::endl;
        return false;
    }
    const char* shStrTab = getRawAccess() + shdrTab[header->e_shstrndx].sh_offset;
    Elf64_Xword shStrTabLen{shdrTab[header->e_shstrndx].sh_size};
    if (shdrTab[header->e_shstrndx].sh_offset + shdrTab[header->e_shstrndx].sh_size > getSize()) {
        std::cerr << "ERROR: unable to extract a section header string table of size " << shdrTab[header->e_shstrndx].sh_size << " at offset " << shdrTab[header->e_shstrndx].sh_offset << " from file with size " << getSize() << std::endl;
        return false;
    }

    // Get the string table, no extra memory allocation neededs
    const char* strTab{getRawAccess() + strTabHdr.sh_offset};
    Elf64_Xword strTabLen{strTabHdr.sh_size};
    if (symTabHdr.sh_entsize != sizeof(Elf64_Sym)) {
        std::cerr << "ERROR: symbol tables with an entry size of " << symTabHdr.sh_entsize << " are not supported" << std::endl;
        return false;
    }

    for (size_t i{0}; i < symTabHdr.sh_info; ++i) {
        if (ELF64_ST_BIND(symTab[i].st_info) != STB_LOCAL) {
            std::cerr << "ERROR: non-local symbol in local portion of symbol table found" << std::endl;
            return false;
        }
        if (symTab[i].st_name >= strTabLen) {
            std::cerr << "ERROR: symbol name could not be retrieved, its index is out of bounds of the string table" << std::endl;
            return false;
        }
        // Ignore the empty symbol
        if (!(symTab[i].st_name == 0 && symTab[i].st_value == 0 && symTab[i].st_size == 0 && symTab[i].st_info == 0 && symTab[i].st_other == 0 && symTab[i].st_shndx == SHN_UNDEF)) {
            // Scan for illegal shndx
            if (symTab[i].st_shndx == SHN_UNDEF || symTab[i].st_shndx == SHN_COMMON || symTab[i].st_shndx == SHN_XINDEX) {
                std::cerr << "ERROR: illegal value " << symTab[i].st_shndx << " for shndx in local symbol" << std::endl;
                return false;
            }
            // Scan for unsupported symbol types
            if (ELF64_ST_TYPE(symTab[i].st_info) == STT_GNU_IFUNC) {
                std::cerr << "ERROR: STT_GNU_IFUNC is unsupported" << std::endl;
                return false;
            }

            // If the section is lost, gets empty section ptr
            std::shared_ptr<InputSection> sectPtr{sections.contains(symTab[i].st_shndx) ? sections[symTab[i].st_shndx] : std::shared_ptr<InputSection>()};
            // Placeholder name
            std::string symName{"empty name"};
            if (auto length{getStringLength(strTab, symTab[i].st_name, strTabLen)}; length != 0) {
                symName = std::string{strTab + symTab[i].st_name, length};
            } else if (ELF64_ST_TYPE(symTab[i].st_info) == STT_SECTION && symTab[i].st_shndx != SHN_ABS && symTab[i].st_shndx != SHN_UNDEF) {
                // If the symbol is referring to a section and has no name, get name from input section
                if (auto length{getStringLength(shStrTab, shdrTab[symTab[i].st_shndx].sh_name, shStrTabLen)}; length != 0) {
                    symName = std::string{shStrTab + shdrTab[symTab[i].st_shndx].sh_name, length};
                }
            }
            // Insertion should always take place and a nullptr should not be returned
            assert(symbolRefs.emplace(i, outputManager.locSymTable.addSymbol(symName, symTab[i], sectPtr)).second && "ERROR: insertion of symbol reference failed");
            assert(symbolRefs[i] && "ERROR: symbol reference is nullptr");
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::processGlobalSyms(OutputManager& outputManager)
// Processes the weak and global symbols
{
    // Get the string table, no extra memory allocation neededs
    const char* strTab{getRawAccess() + strTabHdr.sh_offset};
    Elf64_Xword strTabLen{strTabHdr.sh_size};

    for (size_t i{symTabHdr.sh_info}; i < (symTabHdr.sh_size / symTabHdr.sh_entsize); ++i) {
        if ((ELF64_ST_BIND(symTab[i].st_info) != STB_GLOBAL) && (ELF64_ST_BIND(symTab[i].st_info) != STB_WEAK)) {
            std::cerr << "ERROR: non-global/weak symbol in global/weak portion of symbol table found" << std::endl;
            return false;
        }
        if (symTab[i].st_name >= strTabLen) {
            std::cerr << "ERROR: symbol name could not be retrieved, its index is out of bounds of the string table" << std::endl;
            return false;
        }
        // ignore symbols without name
        if (auto length{getStringLength(strTab, symTab[i].st_name, strTabLen)}; length != 0) {
            // Scan symbols for illegal shndx
            if (symTab[i].st_shndx == SHN_COMMON || symTab[i].st_shndx == SHN_XINDEX) {
                std::cerr << "ERROR: illegal value " << std::hex << symTab[i].st_shndx << " for shndx in global / weak symbol" << std::endl;
                return false;
            }
            if (ELF64_ST_TYPE(symTab[i].st_info) == STT_GNU_IFUNC) {
                std::cerr << "ERROR: STT_GNU_IFUNC is unsupported" << std::endl;
                return false;
            }
            // Fetch the symbol name, to be used as identifier in resolution
            auto symName = std::string{strTab + symTab[i].st_name, length};
            // Needs pointer to its section, empty signifies lost section
            auto sectPtr{sections.contains(symTab[i].st_shndx) ? sections[symTab[i].st_shndx] : std::shared_ptr<InputSection>()};
            // Insertion should always take place and a nullptr should not be returned
            assert(symbolRefs.emplace(i, outputManager.globSymTable.addSymbol(symName, symTab[i], sectPtr)).second && "ERROR: insertion of symbol reference failed");
            assert(symbolRefs[i] && "ERROR: symbol reference is nullptr");
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::processRelocationSection(OutputManager& outputManager, Elf64_Shdr& relocHdr)
// Extracts the individual relocations from memory and stores them in the corresponding input section
{
    /// Supported relocation types
    std::unordered_set<size_t> supportedRelocs{R_X86_64_64, R_X86_64_PC32, R_X86_64_PLT32, R_X86_64_32, R_X86_64_32S};
    /// Supported GOT relocation types
    std::unordered_set<size_t> supportedGOTRelocs{R_X86_64_REX_GOTPCRELX, R_X86_64_GOTPCRELX, R_X86_64_GOTPCREL};
    if (relocHdr.sh_offset + relocHdr.sh_size > getSize()) {
        std::cerr << "ERROR: unable to extract a relocation section of size " << relocHdr.sh_size << " at offset " << relocHdr.sh_offset << " from file with size " << getSize() << std::endl;
        return false;
    }
    // Allocate memory
    TempMemory<Elf64_Rela> relocMemory{relocHdr.sh_size};
    relocMemory.copyInto(getRawAccess() + relocHdr.sh_offset, relocHdr.sh_size);
    if (relocHdr.sh_entsize != sizeof(Elf64_Rela)) {
        std::cerr << "ERROR: relocation sections with an entry size of " << relocHdr.sh_entsize << " are not supported" << std::endl;
        return false;
    }
    if (!sections.contains(relocHdr.sh_info)) {
        std::cerr << "ERROR: Relocation references invalid section" << std::endl;
    }

    for (size_t i{0}; i < (relocHdr.sh_size / relocHdr.sh_entsize); ++i) {
        if (relocMemory[i].r_offset >= sections[relocHdr.sh_info]->sectionHdr.sh_size) {
            std::cerr << "ERROR: relocation offset is outside the referenced section" << std::endl;
            return false;
        }
        if (!symbolRefs.contains(ELF64_R_SYM(relocMemory[i].r_info))) {
            std::cerr << "ERROR: relocation references symbol that is missing" << std::endl;
            return false;
        }
        if (ELF64_ST_BIND(symbolRefs[ELF64_R_SYM(relocMemory[i].r_info)]->definition.st_info) == STB_GLOBAL && symbolRefs[ELF64_R_SYM(relocMemory[i].r_info)]->definition.st_shndx == SHN_UNDEF) {
            std::cerr << "ERROR: undefined but referenced global symbol" << std::endl;
            return false;
        }
        if (symbolRefs[ELF64_R_SYM(relocMemory[i].r_info)]->definition.st_shndx == SHN_ABS) {
            std::cerr << "ERROR: extracted relocation that references symbol with st_shndx " << SHN_ABS << std::endl;
            return false;
        }
        if (supportedGOTRelocs.contains(ELF64_R_TYPE(relocMemory[i].r_info))) {
            // Push back mapping of relocation to got index
            outputManager.sectionTable.globOffTable.gotRelIndex.push_back(GlobalOffsetTable::RelaWrapper{relocMemory[i], outputManager.sectionTable.globOffTable.got.size()});
            // Increase got size
            outputManager.sectionTable.globOffTable.got.push_back(0);
        } else if (!supportedRelocs.contains(ELF64_R_TYPE(relocMemory[i].r_info))) {
            std::cerr << "ERROR: unsupported relocation type " << std::hex << ELF64_R_TYPE(relocMemory[i].r_info) << std::endl;
            return false;
        }
        // Determine appropriate section
        sections[relocHdr.sh_info]->relocations.push_back(relocMemory[i]);
    }
    return true;
}
//---------------------------------------------------------------------------
bool Module::processShdrTab(OutputManager& outputManager)
// Processes the section header table and extracts individual sections
{
    std::unordered_set<size_t> supportedTypes{SHT_PROGBITS, SHT_NOTE, SHT_NOBITS, SHT_INIT_ARRAY, SHT_FINI_ARRAY, SHT_PREINIT_ARRAY};
    std::unordered_set<size_t> ignoredTypes{SHT_NULL, SHT_GROUP, SHT_STRTAB, SHT_SYMTAB};

    const Elf64_Ehdr* header{reinterpret_cast<const Elf64_Ehdr*>(getRawAccess())};

    // The string table that holds the names of the sections, alignment irrelevant
    const char* shStrTab = getRawAccess() + shdrTab[header->e_shstrndx].sh_offset;
    Elf64_Xword shStrTabLen{shdrTab[header->e_shstrndx].sh_size};

    // Get pointers to relevant sections
    for (size_t i{0}; i < header->e_shnum; ++i) {
        if (shdrTab[i].sh_name >= shStrTabLen) {
            std::cerr << "ERROR: section name could not be retrieved, its index is out of bounds of the string table" << std::endl;
            return false;
        }
        // Ignore sections without a name or with certain types
        if (auto length{getStringLength(shStrTab, shdrTab[i].sh_name, shStrTabLen)}; length != 0 && !ignoredTypes.contains(shdrTab[i].sh_type)) {
            if (shdrTab[i].sh_offset + shdrTab[i].sh_size > getSize()) {
                std::cerr << "ERROR: input section has invalid offset " << shdrTab[i].sh_offset << " and size " << shdrTab[i].sh_size << " for a file of size " << getSize() << std::endl;
                return false;
            }
            if (supportedTypes.contains(shdrTab[i].sh_type)) {
                // Give the section a pointer to its module
                auto section{std::make_shared<InputSection>(shdrTab[i], shared_from_this())};
                sections.emplace(i, section);
                if (!outputManager.sectionTable.sortInputSection(section, std::string_view{shStrTab + shdrTab[i].sh_name, length})) {
                    std::cerr << "ERROR: input section could not be sorted" << std::endl;
                    return false;
                }
                // SHT_REL should not be included
            } else if (shdrTab[i].sh_type == SHT_RELA) {
                relocSections.emplace_back(shdrTab[i]);

            } else {
                // Invalid or unrecognized type results in an error
                std::cerr << "ERROR: invalid or unrecognized section type, type is " << shdrTab[i].sh_type << std::endl;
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
    for (auto& relocHdr : relocSections) {
        if (!processRelocationSection(outputManager, relocHdr)) {
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
/// Implementation of ObjectModule
//---------------------------------------------------------------------------
const char* ObjectModule::getRawAccess()
// Provides raw pointer access to the memory of this file
{
    assert(mapping);
    return mapping->getRawAccess();
}
//---------------------------------------------------------------------------
size_t ObjectModule::getSize()
// Returns the size of this file
{
    assert(mapping);
    return mapping->mapSize;
}
//---------------------------------------------------------------------------
/// Implementation of ArchiveModule
//---------------------------------------------------------------------------
bool ArchiveModule::scanArModule(OutputManager& outputManager)
// Scans all the global definitions this module provides, returns true iff it is to be linked
{
    if (symTabHdr.sh_type != SHT_SYMTAB) {
        return false;
    }
    const char* strTab{getRawAccess() + strTabHdr.sh_offset};
    Elf64_Xword strTabLen{strTabHdr.sh_size};

    if (symTabHdr.sh_entsize != sizeof(Elf64_Sym)) {
        std::cerr << "ERROR: symbol tables with an entry size of " << symTabHdr.sh_entsize << " are not supported" << std::endl;
        return false;
    }
    for (size_t i{symTabHdr.sh_info}; i < (symTabHdr.sh_size / symTabHdr.sh_entsize); ++i) {
        if (symTab[i].st_name >= strTabLen) {
            std::cerr << "ERROR: symbol name could not be retrieved, its index is out of bounds of the string table of size " << strTabLen << std::endl;
            return false;
        }
        // ignore symbols without name
        if (auto length{getStringLength(strTab, symTab[i].st_name, strTabLen)}; length != 0) {
            if (symTab[i].st_shndx != SHN_UNDEF && outputManager.globSymTable.isGlobalUndef(std::string{strTab + symTab[i].st_name, length})) {
                return true;
            }
        }
    }
    return false;
}
//---------------------------------------------------------------------------
const char* ArchiveModule::getRawAccess()
// Provides raw pointer access to the memory of this file
{
    return memory.getRawAccess();
}
//---------------------------------------------------------------------------
size_t ArchiveModule::getSize()
// Returns the size of this file
{
    return memory.size;
}
//---------------------------------------------------------------------------
} // namespace cppld
