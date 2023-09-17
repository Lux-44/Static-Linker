#include "lib/Linker.hpp"
#include "ar.h"
#include <cerrno>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <fcntl.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace { // Helper functions
//---------------------------------------------------------------------------
bool isValidELF(const char* objMemory, size_t objSize)
// Checks if the elf header for validity
{
    if (objSize < sizeof(Elf64_Ehdr)) {
        return false;
    }
    std::string_view ident{objMemory, 8};
    if (!(ident[EI_MAG0] == ELFMAG0 && ident[EI_MAG1] == ELFMAG1 && ident[EI_MAG2] == ELFMAG2 && ident[EI_MAG3] == ELFMAG3 && ident[EI_CLASS] == ELFCLASS64 && ident[EI_DATA] == ELFDATA2LSB && ident[EI_VERSION] == EV_CURRENT)) {
        return false;
    }
    const Elf64_Ehdr* header = reinterpret_cast<const Elf64_Ehdr*>(objMemory);
    if (header->e_type != ET_REL || header->e_machine != EM_X86_64 || header->e_version != EV_CURRENT || header->e_shoff == 0 || header->e_shoff >= objSize || header->e_shnum == 0 || header->e_shstrndx == SHN_UNDEF) {
        return false;
    }
    return true;
}
//---------------------------------------------------------------------------
bool isArchive(const char* arMemory, size_t arSize)
// Checks if the file is an archive
{
    if (arSize < SARMAG) {
        return false;
    }
    std::string_view ident{arMemory, SARMAG};
    for (size_t i{0}; i < SARMAG; ++i) {
        if (ident[i] != ARMAG[i]) {
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
size_t findNextArHdr(std::shared_ptr<FileMapping>& mapping, size_t offset)
// Returns the file offset of the next archive header from the provided offset or 0 if no such header found
{
    const char* it{mapping->getRawAccess()};
    for (size_t i{offset}; i < mapping->mapSize; ++i) {
        // End of header found
        if (it[i] == ARFMAG[0] && i + 1 < mapping->mapSize && it[i + 1] == ARFMAG[1]) {
            return i + 2 - sizeof(ar_hdr);
        }
    }
    return 0;
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
bool Linker::processFile(CommandLineParser::FileSpecs& fileSpecs)
// Attempts to open the file and determine if it is an object or archive
{
    if (fileSpecs.pathSearchEnabled) {
        // Is intended as an archive file
        for (auto& searchPath : settings.searchDirs) {
            // Try opening the file
            std::string path;
            if (fileSpecs.dynEnabled == 1) {
                // Test if there is a shared lib of the same name
                if (searchPath.back() == '/') {
                    path = searchPath + "lib" + fileSpecs.name + ".so";
                } else {
                    path = searchPath + "/lib" + fileSpecs.name + ".so";
                }
                int fd{open(path.c_str(), O_RDONLY)};
                if (fd >= 0) {
                    std::cerr << "ERROR: shared library " + path + " found, linking against shared libraries is not supported" << std::endl;
                    close(fd);
                    return false;
                }
            }
            if (searchPath.back() == '/') {
                path = searchPath + "lib" + fileSpecs.name + ".a";
            } else {
                path = searchPath + "/lib" + fileSpecs.name + ".a";
            }
            int fd{open(path.c_str(), O_RDONLY)};
            if (fd >= 0) {
                // File found, close and wrap it properly
                close(fd);
                FDWrapper file{path, O_RDONLY};
                // Create a file mapping and store it
                auto fileMap{std::make_shared<FileMapping>(file)};
                fileTable.push_back(fileMap);
                if (isArchive(fileTable.back()->getRawAccess(), fileTable.back()->mapSize)) {
                    return processArchive(fileMap, path);
                } else {
                    std::cerr << "ERROR: file " + path + " is not a valid archive file" << std::endl;
                    return false;
                }
            }
        }
        // All paths searched but not found
        std::cerr << "ERROR: the archive lib" + fileSpecs.name + ".a has not been found" << std::endl;
        return false;
    } else {
        // May be an object or archive file
        FDWrapper file{fileSpecs.name, O_RDONLY};
        // Create a file mapping and store it
        auto fileMap{std::make_shared<FileMapping>(file)};
        fileTable.push_back(fileMap);
        if (isValidELF(fileTable.back()->getRawAccess(), fileTable.back()->mapSize)) {
            return processObject(fileMap, fileSpecs.name);
        } else if (isArchive(fileTable.back()->getRawAccess(), fileTable.back()->mapSize)) {
            return processArchive(fileMap, fileSpecs.name);
        } else {
            std::cerr << "ERROR: file " + fileSpecs.name + " is not a valid ELF object or archive file" << std::endl;
            return false;
        }
    }
}
//---------------------------------------------------------------------------
bool Linker::processObject(std::shared_ptr<FileMapping> fileMap, std::string& name)
// Attempts to process the file as an ELF object file, returns true iff successful
{
    std::shared_ptr<ObjectModule> objMod{std::make_shared<ObjectModule>(fileMap)};

    if (objMod->extractShdrTabSymTab()) {
        if (!objMod->processShdrTab(outputManager)) {
            std::cerr << "ERROR: sections of file " << name << " could not be processed" << std::endl;
            return false;
        }
        if (!objMod->processSymTab(outputManager)) {
            std::cerr << "ERROR: symbols of file " << name << " could not be processed" << std::endl;
            return false;
        }
        objModuleTable.push_back(objMod);
    } else {
        // If it has no symbol table, ignore the file
        std::cerr << "WARNING: object file " << name << " does not include a symbol table, file is ignored" << std::endl;
    }

    return true;
}
//---------------------------------------------------------------------------
bool Linker::processArchive(std::shared_ptr<FileMapping> fileMap, std::string& name)
// Attempts to process the file as an archive file, returns true iff successful
{
    size_t archOffset{SARMAG};
    while (archOffset < fileMap->mapSize) {
        archOffset = findNextArHdr(fileMap, archOffset);
        if (archOffset == 0) {
            break;
        }

        const ar_hdr* arHdr{reinterpret_cast<const ar_hdr*>(fileMap->getRawAccess() + archOffset)};
        size_t objMemSize;
        try {
            objMemSize = std::stoul(arHdr->ar_size);
        } catch (std::logic_error& e) {
            std::cerr << "ERROR: archive " << name << " could not be processed: " << e.what() << std::endl;
            return false;
        }
        archOffset += sizeof(ar_hdr);

        if (archOffset + objMemSize > fileMap->mapSize) {
            std::cerr << "ERROR: object in archive " << name << " has size " << objMemSize << ", which is cannot fit in the file of size " << fileMap->mapSize << " at offset " << archOffset << std::endl;
            return false;
        }

        // Now at the beginning of object
        TempMemory<char> objMem{objMemSize};
        objMem.copyInto(fileMap->getRawAccess() + archOffset, objMemSize);
        // Ignore if a file in an archive is not a valid ELF file
        if (isValidELF(objMem.getRawAccess(), objMemSize)) {
            // Make it a Module
            std::shared_ptr<ArchiveModule> arMod{std::make_shared<ArchiveModule>(std::move(objMem))};
            // Some archive modules may not have a symtab, quietly ignore
            if (arMod->extractShdrTabSymTab()) {
                if (arMod->scanArModule(outputManager)) {
                    // Treat as normal module to be linked
                    objModuleTable.push_back(arMod);
                    if (!arMod->processShdrTab(outputManager)) {
                        std::cerr << "ERROR: sections of a file in archive " << name << " could not be processed" << std::endl;
                        return false;
                    }
                    if (!arMod->processSymTab(outputManager)) {
                        std::cerr << "ERROR: symbols of a file in archive " << name << " could not be processed" << std::endl;
                        return false;
                    }
                } else {
                    // Archive module that is not yet linked but may be in the future
                    arModuleTable.push_back(arMod);
                }
            }
        }
        archOffset += objMemSize;
    }
    return true;
}
//---------------------------------------------------------------------------
bool Linker::archiveSearch()
// Search all unlinked archive modules
{
    // Iterate as long as there are archives to search and there has been a change in the last iteration
    bool changed{true};
    while (!arModuleTable.empty() && changed) {
        changed = false;
        auto it = arModuleTable.begin();
        while (it != arModuleTable.end()) {
            // Some archive modules may not have a symtab, ignore
            if ((*it)->symTabHdr.sh_type != SHT_NULL && (*it)->scanArModule(outputManager)) {
                // If it defines a global undef symbol, add to objects and remove from the search
                objModuleTable.push_back(*it);

                if (!(*it)->processShdrTab(outputManager)) {
                    std::cerr << "ERROR: sections of a file in archive could not be processed" << std::endl;
                    return false;
                }
                if (!(*it)->processSymTab(outputManager)) {
                    std::cerr << "ERROR: symbols of a file in archive could not be processed" << std::endl;
                    return false;
                }
                it = arModuleTable.erase(it);
                // There has been a change to the symbol table
                changed = true;
            } else {
                ++it;
            }
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool Linker::scanRelocations()
// Scans relocations of all modules for undefined symbols and determines needed GOT entries
{
    for (auto& module : objModuleTable) {
        if (!module->scanRelocations(outputManager)) {
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
int Linker::link(int argc, char** argv)
// Handles the process of linking, returns 1 in case of an error
{
    // Some functions called throughout the linking process may throw an std::runtime_error
    try {
        // Parse arguments
        settings = CommandLineParser::parseArguments(argc, argv);
        if (errno == EINVAL) {
            std::cerr << "ERROR: unable to parse arguments" << std::endl;
            return 1;
        }
        if (settings.inputFiles.empty()) {
            std::cerr << "ERROR: no input files provided, terminating" << std::endl;
            return 0;
        }
        // Process input files
        for (auto& fileSpecs : settings.inputFiles) {
            if (!processFile(fileSpecs)) {
                std::cerr << "ERROR: unable to link the input file " << fileSpecs.name << std::endl;
                return 1;
            }
        }
        // Search not yet linked archives
        if (!archiveSearch()) {
            std::cerr << "ERROR: archive search failed" << std::endl;
            return 1;
        }
        // Scan relocations for illegal attributes or global undefined symbols
        if (!scanRelocations()) {
            std::cerr << "ERROR: scanning of relocations failed" << std::endl;
            return 1;
        }
        // Process sections based on their flags
        outputManager.sectionTable.groupSections();
        outputManager.generateShdrs();
        outputManager.sectionTable.generatePhdrs();
        outputManager.sectionTable.assignAddresses();
        // Adjust symbols with final addresses
        outputManager.adjustSymbols();
        // Write the final output file
        outputManager.writeOutputFile(settings.outputFile, settings.entrySymbol);
        return 0;
    } catch (std::runtime_error& e) {
        std::cerr << "ERROR: runtime error caught: " << e.what() << std::endl;
        return 1;
    }
}
//---------------------------------------------------------------------------
} // namespace cppld
