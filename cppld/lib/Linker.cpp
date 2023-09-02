#include "lib/Linker.hpp"
#include "ar.h"
#include <array>
#include <cerrno>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <fcntl.h>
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
bool Linker::processFile(const std::string& fileName)
// Attempts to open the file and determine if it is an object or archive
{
    // Open file
    FDWrapper file{fileName, O_RDONLY};

    if (file.size < 8) {
        std::cerr << "ERROR: size of file " + fileName + " is less than 8 byte" << std::endl;
        return false;
    }
    // Check first 8 bytes if archive or elf
    std::array<unsigned char, 8> ident;
    if (read(file.fd, &ident, 8) == -1) {
        std::cerr << "ERROR: file " + fileName + " could not be read" << std::endl;
        return false;
    }
    // Reset the file offset
    if (lseek(file.fd, 0, SEEK_SET) != 0) {
        std::cerr << "ERROR: offset of file " + fileName + " could not be reset" << std::endl;
        return false;
    }

    if (isValidELfID(ident)) {
        return processObject(file);
    } else if (isArchive(ident)) {
        return processArchive(file);
    } else {
        std::cerr << "ERROR: file " + fileName + " is not a valid ELF object or archive file" << std::endl;
        return false;
    }
}
//---------------------------------------------------------------------------
bool Linker::processObject(FDWrapper& file) {
    moduleTable.push_back(std::make_shared<Module>(file));

    std::cout << "module made" << std::endl;

    if (!moduleTable.back()->processSectionHdrTab(outputManager)) {
        return false;
    }

    if (!moduleTable.back()->processSymTab(outputManager)) {
        return false;
    }
    return true;
}
//---------------------------------------------------------------------------
bool Linker::processArchive(FDWrapper& file)
// Attempt to process the file as an archive file, calls functions that may throw an std::runtime_error
{
    (void) file;
    // Open archive
    // foreach member, make a module, do section header table
    // need new member for archive symres
    return true;
}
//---------------------------------------------------------------------------
bool Linker::archiveSearch() {
    /*auto globUndef{outputManager.globSymTable.getGlobalUndef()};
    while (!globUndef.empty()) {
    }*/
    return true;
}
//---------------------------------------------------------------------------
bool Linker::scanRelocations()
// Scans relocations of all modules for undefined symbols and determines needed GOT entries
{
    for (auto& module : moduleTable) {
        // module.scanRelocations(outputManager);
        if (!module->scanRelocations(outputManager)) {
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
int Linker::link(int argc, char** argv)
// Handles the process of linking, catches exceptions and returns -1 in case of an error
{
    settings = CommandLineParser::parseArguments(argc, argv);
    if (errno == EINVAL) {
        std::cerr << "ERROR: unable to parse arguments" << std::endl;
        return -1;
    }
    for (const auto& file : settings.inputFiles) {
        try {
            if (!processFile(file)) {
                return -1;
            }
        } catch (std::runtime_error& e) {
            std::cerr << e.what() << std::endl;
            return -1;
        }
    }
    std::cout << "files done" << std::endl;

    //TODO do archive search
    archiveSearch();
    outputManager.sectionTable.groupSections();
    if (!scanRelocations()) {
        std::cerr << "ERROR: fatal error detected while scanning relocations" << std::endl;
        return -1;
    }
    outputManager.generateShdrs();
    outputManager.sectionTable.generatePhdrs();
    outputManager.sectionTable.assignAddresses();
    outputManager.adjustSymbols();
    outputManager.writeOutputFile(settings.outputFile, settings.entrySymbol);
    return 0;
}
//---------------------------------------------------------------------------
} // namespace cppld
