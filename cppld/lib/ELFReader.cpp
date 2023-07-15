#include "lib/ELFReader.hpp"
#include <array>
#include <cerrno>
#include <iostream>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Namespace for helper functions
//---------------------------------------------------------------------------
namespace {
bool isELFHeader(const std::array<unsigned char, 4>& ident) {
    return ident[0] == ELFMAG0 && ident[1] == ELFMAG1 && ident[2] == ELFMAG2 && ident[3] == ELFMAG3;
}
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
} // namespace
//---------------------------------------------------------------------------
/// Implementation of File
//---------------------------------------------------------------------------
ELFReader::FDWrapper::FDWrapper(const std::string& fileName) : fd(open(fileName.c_str(), O_RDONLY)) {
    if (fd < 0) {
        // errno set by open
        std::cerr << "file could not be oppened" << std::endl;
        return;
    }
    // create a stat struct
    struct stat sb;
    if (fstat(fd, &sb) == -1) {
        // errno set by fstat
        std::cerr << "stats" << std::endl;
    }
    size = sb.st_size;
}
//---------------------------------------------------------------------------
ELFReader::FDWrapper::~FDWrapper() {
    if (fd >= 0) {
        close(fd);
    }
}
//---------------------------------------------------------------------------
ELFReader::FDWrapper::FDWrapper(FDWrapper&& other) noexcept
/// Move constructor
{
    if (fd != other.fd) {
        fd = other.fd;
        other.fd = -1;
    }
}
//---------------------------------------------------------------------------
ELFReader::FDWrapper& ELFReader::FDWrapper::operator=(FDWrapper&& other) noexcept
/// Move assignment
{
    if (fd != other.fd) {
        fd = other.fd;
        other.fd = -1;
    }
    return *this;
}
//---------------------------------------------------------------------------
/// Implementation of Module
//---------------------------------------------------------------------------
ELFReader::Module::Module(const std::string& fileName, const FDWrapper& file) : fileName(fileName) {
    //TODO get size dynamically
    // map the whole file
    auto map = (mmap(nullptr, file.size, PROT_READ, MAP_PRIVATE, file.fd, 0));
    header = static_cast<Elf64_Ehdr*>(map);

    Elf64_Shdr* sections = reinterpret_cast<Elf64_Shdr*>(static_cast<unsigned char*>(map) + header->e_shoff);
    //std::cout << alignof(Elf64_Shdr) << std::endl;
    //std::cout << header->e_shoff % alignof(Elf64_Shdr) << std::endl;

    for (size_t i{0}; i < header->e_shnum; ++i) {
        if (sections[i].sh_addralign != 0) {
            // std::cout << sections->sh_name << std::endl;

            std::cout << sections[i].sh_offset % sections[i].sh_addralign << std::endl;
        }
        if (sections[i].sh_type == SHT_SYMTAB) {
            // Elf64_Sym* symtab = static_cast<Elf64_Sym*>(mmap(NULL, sections[i].sh_size, PROT_READ, MAP_PRIVATE, file.fd, sections[i].sh_offset));
            /* for (size_t j{0}; j < (sections[i].sh_size / sections[i].sh_entsize); ++j) {
                if (STB_GLOBAL == ELF64_ST_BIND(symtab[j].st_info)) {
                    std::cout << j << "  STB_GLOBAL" << std::endl;
                }
            }*/
            // break;
        }
    }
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

    if (file.size < 4) {
        //TODO errno
        std::cerr << "file too small" << std::endl;
        return false;
    }
    //look at the first 8 bytes if archive or elf
    std::array<unsigned char, 4> ident;
    if (read(file.fd, &ident, 4) == -1) {
        //TODO errno
        std::cerr << "error in read" << std::endl;
        return false;
    }
    if (!isELFHeader(ident)) {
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
}
*/