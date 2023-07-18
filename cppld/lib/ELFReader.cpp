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
    Module module{fileName, file, globSymTable};

    return true;
}
//---------------------------------------------------------------------------
}; // namespace cppld

/*int main(int argc, const char* argv[]) {
    cppld::ELFReader read;
    read.attemptProcessFile(std::string{argv[1]});
    return 0;
}*/
