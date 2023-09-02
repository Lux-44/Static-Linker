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
size_t findNextArHdr(std::shared_ptr<FileMapping>& mapping, size_t offset)
// Returns the offset of the next archive header in the file from the provided offset or 0 if no such header found
{
    char* it{static_cast<char*>(mapping->map)};
    for (size_t i{offset}; i < mapping->mapSize; ++i) {
        // End of header found
        if (it[i] == ARFMAG[0] && i + 1 < mapping->mapSize && it[i + 1] == ARFMAG[1]) {
            return i + 2 - sizeof(ar_hdr);
        }
    }
    return 0;
}
//---------------------------------------------------------------------------
bool Linker::processFile(const std::string& fileName)
// Attempts to open the file and determine if it is an object or archive
{
    // Open file
    FDWrapper file{fileName, O_RDONLY};

    // Create a file mapping and store it
    fileTable.push_back(std::make_shared<FileMapping>(file));

    if (fileTable.back()->isValidELF()) {
        return processObject();
    } else if (fileTable.back()->isArchive()) {
        return processArchive();
    } else {
        std::cerr << "ERROR: file " + fileName + " is not a valid ELF object or archive file" << std::endl;
        return false;
    }
}
//---------------------------------------------------------------------------
bool Linker::processObject() {
    moduleTable.push_back(std::make_shared<ObjectModule>(fileTable.back()));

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
bool Linker::processArchive()
// Attempt to process the file as an archive file
{
    auto& fileMap{fileTable.back()};
    size_t archOffset{SARMAG};
    while (archOffset < fileMap->mapSize) {
        // archOffset = findNextArHdr(fileMap, archOffset);
        //   ar_hdr* arHdr{reinterpret_cast<ar_hdr*>(fileMap->map)};
        //TODO find safer way to do this
        //   size_t arMemSize{std::stoul(arHdr->ar_size)};
        // archOffset += sizeof(ar_hdr);
        //TODO read ahead to check if really elf without casting and find out size
        //TODO then get temp mem and memcopy into it
    }
    return true;
}
//---------------------------------------------------------------------------
bool Linker::archiveSearch() {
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
