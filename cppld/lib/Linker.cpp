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
    std::array<unsigned char, 8> magic{'!', '<', 'a', 'r', 'c', 'h', '>', '\n'};
    for (size_t i{0}; i < 8; ++i) {
        if (ident[i] != magic[i]) {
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
bool Linker::attemptProcessFile(const std::string& fileName) {
    //open file
    FDWrapper file{fileName};
    if (file.fd == -1) {
        std::cerr << "ERROR: error in open" << std::endl;
        return false;
    }

    if (file.size < 8) {
        std::cerr << "ERROR: file too small" << std::endl;
        return false;
    }
    // look at the first 8 bytes if archive or elf
    std::array<unsigned char, 8> ident;
    if (read(file.fd, &ident, 8) == -1) {
        std::cerr << "ERROR: error in read" << std::endl;
        return false;
    }
    // Reset the file offset
    lseek(file.fd, -8, SEEK_CUR);

    if (isValidELfID(ident)) {
        // Attempt to process the file as an ELF object file
        Module module{file};
        module.processSectionHdrTab(outputInfo);
        // TODO might be error state
        module.processSymTab(outputInfo);
        moduleTable.push_back(std::move(module));
        return true;
    } else if (isArchive(ident)) {
        // Add to libraries
        addLibraries.emplace_back(fileName);
        return true;
    }
    return false;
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
        module.scanRelocations(outputInfo);
    }
}
//---------------------------------------------------------------------------
void Linker::generatePhdrs() {
    // R PHDR segment
    // Elf64_Phdr phdr{PT_PHDR,PF_R,0,};
    // R LOAD segment, includes elf header
    // RE LOAD segment, text
    // RW LOAD segment, data
    // R TLS segment
}
//---------------------------------------------------------------------------
void Linker::link(std::vector<std::string_view>& args) {
    settings = CommandLineParser::parseArguments(args);
    if (errno == EINVAL) {
        std::cerr << "ERROR: unable to parse arguments" << std::endl;
        return;
    }

    for (const auto& file : settings.inputFiles) {
        if (!attemptProcessFile(file)) {
            std::cerr << "ERROR: unable to process input file" << std::endl;
            return;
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
}
//---------------------------------------------------------------------------
} // namespace cppld
