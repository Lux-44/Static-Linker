#include "lib/FileMapping.hpp"
#include <array>
#include <cassert>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <ar.h>
#include <elf.h>
#include <sys/mman.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
bool FileMapping::isValidELF()
// Checks if the first 8 byte of an elf header provide the correct magic, class, lsbf encoding, version
{
    if (mapSize < sizeof(Elf64_Ehdr)) {
        std::cerr << "ERROR: file is too small to contain an ELF header" << std::endl;
        return false;
    }

    std::string_view ident{static_cast<char*>(map), 8};

    if (!(ident[EI_MAG0] == ELFMAG0 && ident[EI_MAG1] == ELFMAG1 && ident[EI_MAG2] == ELFMAG2 && ident[EI_MAG3] == ELFMAG3 && ident[EI_CLASS] == ELFCLASS64 && ident[EI_DATA] == ELFDATA2LSB && ident[EI_VERSION] == EV_CURRENT)) {
        std::cerr << "ERROR: invalid values in ident of ELF header" << std::endl;
        return false;
    }

    // This cast is okay because map is aligned
    Elf64_Ehdr* header = static_cast<Elf64_Ehdr*>(map);
    // Check for invalid header attributes
    if (header->e_type != ET_REL || header->e_shoff == 0 || header->e_shstrndx == SHN_UNDEF) {
        std::cerr << "ERROR: ELF header has invalid attributes" << std::endl;
        return false;
    }
    return true;
}
//---------------------------------------------------------------------------
bool FileMapping::isArchive()
// Checks if the file is an archive
{
    if (mapSize < SARMAG) {
        std::cerr << "ERROR: file is too small to be a valid archive file" << std::endl;
        return false;
    }

    std::string_view ident{static_cast<char*>(map), SARMAG};
    for (size_t i{0}; i < SARMAG; ++i) {
        if (ident[i] != ARMAG[i]) {
            std::cerr << "ERROR: file does not contain a valid ARMAG" << std::endl;
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
FileMapping::FileMapping(const FDWrapper& file) : mapSize(file.size)
// Performs a mapping of the file content and verifies the validity of header attributes, throws an std::runtime_error if this fails
{
    // Map the whole file
    map = (mmap(nullptr, mapSize, PROT_READ, MAP_PRIVATE, file.fd, 0));
    if (map == MAP_FAILED) {
        throw std::runtime_error("ERROR: mapping of input file failed");
    }
}
//---------------------------------------------------------------------------
FileMapping::~FileMapping()
// Unmaps the mapping
{
    std::cout << "haaaii from mapping" << std::endl;

    if (map != MAP_FAILED) {
        munmap(map, mapSize);
    }
}
//---------------------------------------------------------------------------
} // namespace cppld