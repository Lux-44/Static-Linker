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
const char* FileMapping::getRawAccess() {
    assert(map);
    return static_cast<const char*>(map);
}
//---------------------------------------------------------------------------
} // namespace cppld