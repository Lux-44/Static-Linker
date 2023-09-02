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
    // This cast is okay because map is aligned
    Elf64_Ehdr* header = static_cast<Elf64_Ehdr*>(map);

    std::string_view ident{static_cast<char*>(map), 8};

    return ident[EI_MAG0] == ELFMAG0 && ident[EI_MAG1] == ELFMAG1 && ident[EI_MAG2] == ELFMAG2 && ident[EI_MAG3] == ELFMAG3 && ident[EI_CLASS] == ELFCLASS64 && ident[EI_DATA] == ELFDATA2LSB && ident[EI_VERSION] == EV_CURRENT;
    // Check for invalid header attributes
    if (header->e_type != ET_REL || header->e_shoff == 0 || header->e_shstrndx == SHN_UNDEF) {
        throw std::runtime_error("ERROR: input file has invalid attributes");
    }
}
//---------------------------------------------------------------------------
bool FileMapping::isArchive()
// Checks if the file is an archive
{
    std::string_view ident{static_cast<char*>(map), 8};
    for (size_t i{0}; i < 8; ++i) {
        if (ident[i] != ARMAG[i]) {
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