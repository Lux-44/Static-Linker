#include "lib/Linker.hpp"
#include <array>
#include <cerrno>
#include <iostream>
#include <string_view>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Namespace for helper functions
//---------------------------------------------------------------------------
namespace {
bool isValidELfID(const std::array<unsigned char, 8>& ident)
/// Checks if the first 8 byte of an elf header provide the correct magic, class, lsbf encoding, version
{
    return ident[EI_MAG0] == ELFMAG0 && ident[EI_MAG1] == ELFMAG1 && ident[EI_MAG2] == ELFMAG2 && ident[EI_MAG3] == ELFMAG3 && ident[EI_CLASS] == ELFCLASS64 && ident[EI_DATA] == ELFDATA2LSB && ident[EI_VERSION] == EV_CURRENT;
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
} // namespace
//---------------------------------------------------------------------------
/// Implementation of Linker
//---------------------------------------------------------------------------
bool Linker::attemptProcessFile(const std::string& fileName) {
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
    if (!isValidELfID(ident)) {
        return false;
    }
    lseek(file.fd, -4, SEEK_CUR);
    Module module{fileName, file, globSymTable};

    return true;
}
//---------------------------------------------------------------------------
void Linker::link(std::vector<std::string_view>& args) {
    settings = CommandLineParser::parseArguments(args);
    if (errno == EINVAL) {
        return;
    }

    for (const auto& file : settings.inputFiles) {
     attemptProcessFile(file);
    }
}
//---------------------------------------------------------------------------
} // namespace cppld
 