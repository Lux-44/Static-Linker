#include "lib/Module.hpp"
#include <sys/mman.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
size_t getStringLength(char* strtab, size_t index) {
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
    header = static_cast<Elf64_Ehdr*>(map);

    Elf64_Shdr* sections = reinterpret_cast<Elf64_Shdr*>(static_cast<unsigned char*>(map) + header->e_shoff);

    char* strtab{nullptr};
    Elf64_Sym* symtab{nullptr};
    char* symStrTab{nullptr};
    Elf64_Shdr* symtabHdr{nullptr};

    // Get pointers to relevant sections
    for (size_t i{0}; i < header->e_shnum; ++i) {
        if (sections[i].sh_type == SHT_STRTAB) {
            strtab = static_cast<char*>(map) + sections[i].sh_offset;
        }
        if (sections[i].sh_type == SHT_SYMTAB) {
            symtab = reinterpret_cast<Elf64_Sym*>(static_cast<unsigned char*>(map) + sections[i].sh_offset);
            symStrTab = static_cast<char*>(map) + sections[sections[i].sh_link].sh_offset;
            symtabHdr = sections + i;
        }
    }

    for (size_t j{0}; j < symtabHdr->sh_info; ++j) {
        if (symtab[j].st_shndx == SHN_UNDEF) {
            // TODO here be error
        }
    }
    for (size_t j{symtabHdr->sh_info}; j < (symtabHdr->sh_size / symtabHdr->sh_entsize); ++j) {
        // ignore symbols without name
        if (auto length{getStringLength(symStrTab, symtab[j].st_name)}; length != 0) {
            //   std::cout << std::string_view{symStrTab + symtab[j].st_name, length} << std::endl;
            auto symName = std::string{symStrTab + symtab[j].st_name, length};

            // symDef may or may not be newly created
            auto& symDef = globSymTable.symbolTable[symName];

            SymbolTable::SymbolRef symRef;
            symRef.symbolDef = std::make_unique<SymbolTable::SymbolDef>(symDef);
            globSyms.push_back(std::move(symRef));

            switch (ELF64_ST_BIND(symtab[j].st_info)) {
                case STB_GLOBAL:
                    if (symtab[j].st_shndx == SHN_UNDEF) {
                        symDef.binding = SymbolTable::SymbolDef::Binding::GLOBAL;
                    } else {
                        if (symDef.binding == SymbolTable::SymbolDef::Binding::GLOBAL && symDef.status == SymbolTable::SymbolDef::Status::DEFINED) {
                            // TODO here be error
                        } else {
                            symDef.binding = SymbolTable::SymbolDef::Binding::GLOBAL;
                            symDef.status = SymbolTable::SymbolDef::Status::DEFINED;
                            //TODO change actual definition
                        }
                    }
                    break;
                case STB_WEAK:
                    if (symtab[j].st_shndx != SHN_UNDEF) {
                        if (symDef.status == SymbolTable::SymbolDef::Status::UNDEFINED) {
                            symDef.status = SymbolTable::SymbolDef::Status::DEFINED;
                        }
                    }
                    break;
                default:
                    // TODO here be error
                    break;
            }
        }
    }

    /*for (size_t i{0}; i < header->e_shnum; ++i) {
        std::cout << std::string_view{strtab + sections[i].sh_name, getStringLength(strtab, sections[i].sh_name)} << std::endl;
        if (sections[i].sh_type == SHT_SYMTAB) {
            Elf64_Sym* symtab = reinterpret_cast<Elf64_Sym*>(static_cast<unsigned char*>(map) + sections[i].sh_offset);
            char* symStrTab = static_cast<char*>(map) + sections[sections[i].sh_link].sh_offset;
            for (size_t j{0}; j < sections[i].sh_info; ++j) {
                if (symtab[j].st_shndx == SHN_UNDEF) {
                    // TODO here be error
                }
            }
            for (size_t j{sections[i].sh_info}; j < (sections[i].sh_size / sections[i].sh_entsize); ++j) {
                // ignore symbols without name
                if (auto length{getStringLength(symStrTab, symtab[j].st_name)}; length != 0) {
                    std::cout << std::string_view{symStrTab + symtab[j].st_name, length} << std::endl;
                    // binding
                    switch (ELF64_ST_BIND(symtab[j].st_info)) {
                        case STB_GLOBAL:
                            if (symtab[j].st_shndx == SHN_UNDEF) {
                            } else {
                            }
                            break;
                        case STB_WEAK:
                            break;
                        default:
                            // TODO here be error
                            break;
                    }
                }
            }
            //   break;
        }
    }*/
}
//---------------------------------------------------------------------------
/*Module::~Module() {
    //TODO unmap/free all memory
}*/
//---------------------------------------------------------------------------
} // namespace cppld