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
bool Linker::processFile(const std::string& fileName)
// Attempts to open the file and determine if it is an object or archive
{
    // Open file
    FDWrapper file{fileName, O_RDONLY};

    if (file.size < 8) {
        std::cerr << "ERROR: size of file " + fileName + " is less than 8 byte" << std::endl;
        return false;
    }

    // Create a file mapping and store it
    fileMappings.push_back(std::make_shared<FileMapping>(file));

    if (fileMappings.back()->isValidELF()) {
        return processObject();
    } else if (fileMappings.back()->isArchive()) {
        return processArchive(file);
    } else {
        std::cerr << "ERROR: file " + fileName + " is not a valid ELF object or archive file" << std::endl;
        return false;
    }
}
//---------------------------------------------------------------------------
bool Linker::processObject() {
    moduleTable.push_back(std::make_shared<ObjectModule>(fileMappings.back()));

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
