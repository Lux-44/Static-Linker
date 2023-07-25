#include "lib/Module.hpp"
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

Module::Module(std::string_view fileName, const FDWrapper& file, SymbolTable& globSymTable) : fileName(fileName) {
    // Map the whole file
    auto map = (mmap(nullptr, file.size, PROT_READ, MAP_PRIVATE, file.fd, 0));
    Elf64_Ehdr* header = static_cast<Elf64_Ehdr*>(map);

    Elf64_Shdr* sections = reinterpret_cast<Elf64_Shdr*>(static_cast<unsigned char*>(map) + header->e_shoff);

    if (header->e_shoff == 0 || header->e_shstrndx == SHN_UNDEF) {
        // TODO error state
        return;
    }
    // The string table that holds the names of the sections
    char* shStrTab = static_cast<char*>(map) + sections[header->e_shstrndx].sh_offset;
    Elf64_Sym* symtab{nullptr};
    char* symStrTab{nullptr};
    Elf64_Shdr* symtabHdr{nullptr};

    // Get pointers to relevant sections
    for (size_t i{0}; i < header->e_shnum; ++i) {
        if (auto length{getStringLength(shStrTab, sections[i].sh_name)}; length != 0) {
            sectionTable.emplace(std::string{shStrTab + sections[i].sh_name, length}, Section{});
        }
        if (sections[i].sh_type == SHT_SYMTAB) {
            symtab = reinterpret_cast<Elf64_Sym*>(static_cast<unsigned char*>(map) + sections[i].sh_offset);
            symStrTab = static_cast<char*>(map) + sections[sections[i].sh_link].sh_offset;
            symtabHdr = sections + i;
        }
    }

    // Scan local symbols for illegal shndx
    for (size_t j{0}; j < symtabHdr->sh_info; ++j) {
        if (symtab[j].st_shndx == SHN_UNDEF || symtab[j].st_shndx == SHN_COMMON || symtab[j].st_shndx == SHN_XINDEX) {
            // TODO here be error
        }
    }

    for (size_t j{symtabHdr->sh_info}; j < (symtabHdr->sh_size / symtabHdr->sh_entsize); ++j) {
        // ignore symbols without name
        if (auto length{getStringLength(symStrTab, symtab[j].st_name)}; length != 0) {
            // Scan symbols for illegal shndx
            if (symtab[j].st_shndx == SHN_COMMON || symtab[j].st_shndx == SHN_XINDEX) {
                // TODO here be error
            }
            // Fetch the symbol name, to be used as identifiere in resolution
            auto symName = std::string{symStrTab + symtab[j].st_name, length};

            // symDef may or may not be newly created
            auto& symDef = globSymTable.lookupSymbol(symName);

            if (globSymTable.addSymbol(symDef, symtab[j])) {
                SymbolTable::SymbolRef symRef{symDef};
                symTableFile.push_back(std::move(symRef));
            } else {
                // TODO here be error
            }
        }
    }
}
//---------------------------------------------------------------------------
/*Module::~Module() {
    //TODO unmap/free all memory
}*/
//---------------------------------------------------------------------------
} // namespace cppld