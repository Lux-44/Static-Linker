#include "lib/Linker.hpp"
#include "ar.h"
#include <array>
#include <cerrno>
#include <iostream>
#include <stdexcept>
#include <string_view>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Namespace for helper functions
//---------------------------------------------------------------------------
namespace {
//---------------------------------------------------------------------------
bool isValidELfID(const std::array<unsigned char, 8>& ident)
// Checks if the first 8 byte of an elf header provide the correct magic, class, lsbf encoding, version
{
    return ident[EI_MAG0] == ELFMAG0 && ident[EI_MAG1] == ELFMAG1 && ident[EI_MAG2] == ELFMAG2 && ident[EI_MAG3] == ELFMAG3 && ident[EI_CLASS] == ELFCLASS64 && ident[EI_DATA] == ELFDATA2LSB && ident[EI_VERSION] == EV_CURRENT;
}
//---------------------------------------------------------------------------
bool isArchive(const std::array<unsigned char, 8>& ident)
// Checks if the file is an archive
{
    for (size_t i{0}; i < 8; ++i) {
        if (ident[i] != ARMAG[i]) {
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
/// Implementation of Linker
//---------------------------------------------------------------------------
void Linker::processFile(const std::string& fileName)
// Attempts to open the file and determine if it is an object or archive, throws std::runtime_error if this fails
{
    // Open file
    FDWrapper file{fileName};

    if (file.size < 8) {
        throw std::runtime_error("ERROR: size of file " + fileName + " is less than 8 byte");
    }
    // Check first 8 bytes if archive or elf
    std::array<unsigned char, 8> ident;
    if (read(file.fd, &ident, 8) == -1) {
        throw std::runtime_error("ERROR: file " + fileName + " could not be read");
    }
    // Reset the file offset
    if (lseek(file.fd, -8, SEEK_CUR) != 0) {
        throw std::runtime_error("ERROR: offset of file " + fileName + " could not be reset");
    }

    if (isValidELfID(ident)) {
        processObject(file);
    } else if (isArchive(ident)) {
        processArchive(file);
    } else {
        throw std::runtime_error("ERROR: file " + fileName + " is not a valid ELF object or archive file");
    }
}
//---------------------------------------------------------------------------
void Linker::processObject(FDWrapper& file) {
    // Attempt to process the file as an ELF object file
    auto module{std::make_shared<Module>(Module{file})};
    moduleTable.emplace_back();
    module->processSectionHdrTab(outputInfo);
    module->processSymTab(outputInfo);
}
//---------------------------------------------------------------------------
void Linker::processArchive(FDWrapper& file)
// Attempt to process the file as an archive file, calls functions that may throw an std::runtime_error
{
    (void) file;
    // Open archive
    // foreach member, make a module, do section header table
    // need new member for archive symres
}
//---------------------------------------------------------------------------
bool Linker::archiveSearch() {
    auto globUndef{outputInfo.globSymTable.getGlobalUndef()};
    while (!globUndef.empty()) {
    }
    return true;
}
//---------------------------------------------------------------------------
void Linker::scanRelocations()
// Scans relocations of all modules for undefined symbols and determines needed GOT entries
{
    for (auto& module : moduleTable) {
        module->scanRelocations(outputInfo);
    }
}
//---------------------------------------------------------------------------
void Linker::generatePhdrs() {
    // R PHDR segment
    // Elf64_Phdr phdr{PT_PHDR,PF_R,64,};
    // R LOAD segment, includes elf header
    // Elf64_Phdr rload{PT_LOAD,PF_R,0,};

    // RE LOAD segment, text
    // RW LOAD segment, data
    // R TLS segment
}
//---------------------------------------------------------------------------
int Linker::link(std::vector<std::string_view>& args)
// Handles the process of linking, catches exceptions and returns -1 in case of an error
{
    settings = CommandLineParser::parseArguments(args);
    if (errno == EINVAL) {
        std::cerr << "ERROR: unable to parse arguments" << std::endl;
        return -1;
    }

    for (const auto& file : settings.inputFiles) {
        try {
            processFile(file);
        } catch (std::runtime_error& e) {
            std::cerr << e.what() << std::endl;
            return -1;
        }
    }
    //TODO do archive search
    archiveSearch();
    //TODO merge sections
    //TODO allocate synthetcs
    outputInfo.allocateTables();
    //TODO sort sections
    outputInfo.sectionTable.sortSections();
    //TODO scan relocations
    scanRelocations();
    //TODO generate program headers
    generatePhdrs();
    return 0;
}
//---------------------------------------------------------------------------
} // namespace cppld
