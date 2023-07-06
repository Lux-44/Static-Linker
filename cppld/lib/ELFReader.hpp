#ifndef H_lib_ELFReader
#define H_lib_ELFReader
//---------------------------------------------------------------------------
#include <iostream>
#include <string>
#include <elf.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
class ELFReader {
    public:
    void parseELF(const std::string& fileName) {
        Elf64_Ehdr* header;
        //open file
        int fd{open(fileName.c_str(), O_RDWR)};
        if (fd < 0) {
            std::cerr << "file could not be oppened" << std::endl;
        }

        //create a stat struct
        struct stat sb;
        if (stat(fileName.c_str(), &sb) == -1) {
            std::cerr << "stats" << std::endl;
        }

        auto map = (mmap(NULL, sb.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
        header = reinterpret_cast<Elf64_Ehdr*>(map);
        Elf64_Shdr* sections = reinterpret_cast<Elf64_Shdr*>(reinterpret_cast<unsigned char*>(map) + header->e_shoff);

        for (size_t i{0}; i < header->e_shnum; ++i) {
            if (sections[i].sh_type == SHT_SYMTAB) {
                Elf64_Sym* symtab = reinterpret_cast<Elf64_Sym*>(reinterpret_cast<unsigned char*>(map) + sections[i].sh_offset);
                for (size_t j{0}; j < (sections[i].sh_size / sections[i].sh_entsize); ++j) {
                    if (STB_GLOBAL == ELF64_ST_BIND(symtab[j].st_info)) {
                        std::cout << j << "  STB_GLOBAL" << std::endl;
                    }
                }
                break;
            }
        }
        munmap(map, sb.st_size);
        close(fd);
    }
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif