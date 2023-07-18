#include "lib/ELFReader.hpp"
#include <array>
#include <cerrno>
#include <iostream>
#include <string_view>
#include <sys/mman.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Namespace for helper functions
//---------------------------------------------------------------------------
namespace {
bool isValidELFHdr(const std::array<unsigned char, 8>& ident) {
    return ident[0] == ELFMAG0 && ident[1] == ELFMAG1 && ident[2] == ELFMAG2 && ident[3] == ELFMAG3 && ident[4] == ELFCLASS64;
}
//---------------------------------------------------------------------------
/*
bool isArchiveHeader(const std::array<unsigned char, 8>& ident) {
    std::array<unsigned char, 8> magic{'!', '<', 'a', 'r', 'c', 'h', '>', '\n'};
    for (size_t i{0}; i < 8; ++i) {
        if (ident[i] != magic[i]) {
            return false;
        }
    }
    return true;
}*/
//---------------------------------------------------------------------------
size_t getStringLength(char* strtab, size_t index) {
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
ELFReader::Module::Module(const std::string& fileName, const FDWrapper& file, std::unordered_map<std::string, SymbolDef>& globSymTable) : fileName(fileName) {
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
             symtabHdr = sections+i;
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
                    std::cout << std::string_view{symStrTab + symtab[j].st_name, length} << std::endl;
                    // binding
                    switch (ELF64_ST_BIND(symtab[j].st_info)) {
                        case STB_GLOBAL:
                            if (symtab[j].st_shndx == SHN_UNDEF) {
                                
                            } else {
                            }
                            break;
                        case STB_WEAK:
                        if (symtab[j].st_shndx == SHN_UNDEF) {
                            } else {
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
ELFReader::Module::~Module() {
    //TODO unmap/free all memory
}
//---------------------------------------------------------------------------
/// Implementation of ELFReader
//---------------------------------------------------------------------------
bool ELFReader::attemptProcessFile(const std::string& fileName) {
    //open file
    FDWrapper file{fileName};
    //TODO look errno

    if (file.size < 8) {
        //TODO errno
        std::cerr << "file too small" << std::endl;
        return false;
    }
    //look at the first 8 bytes if archive or elf
    std::array<unsigned char, 8> ident;
    if (read(file.fd, &ident, 8) == -1) {
        //TODO errno
        std::cerr << "error in read" << std::endl;
        return false;
    }
    if (!isValidELFHdr(ident)) {
        return false;
    }
    lseek(file.fd, -4, SEEK_CUR);
    Module module{fileName, file};

    return true;
}
//---------------------------------------------------------------------------
}; // namespace cppld

/*int main(int argc, const char* argv[]) {
    cppld::ELFReader read;
    read.attemptProcessFile(std::string{argv[1]});
    return 0;
}*/
