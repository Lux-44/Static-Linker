#ifndef H_lib_Linker
#define H_lib_Linker
//---------------------------------------------------------------------------
#include "lib/CommandLineParser.hpp"
#include "lib/Module.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// The central component that controls the linking process
class Linker {
    //---------------------------------------------------------------------------
    /// The settings obtained from parsing the command line arguments
    CommandLineParser::Settings settings;
    //---------------------------------------------------------------------------
    /// Stores all File Mappings, stored as shared_ptr because shared ownership with object modules
    std::vector<std::shared_ptr<FileMapping>> fileTable;
    //---------------------------------------------------------------------------
    /// Stores all modules that are linked, stored as shared_ptr because shared ownership with input sections
    std::vector<std::shared_ptr<Module>> objModuleTable;
    //---------------------------------------------------------------------------
    /// Stores all archive modules that are not yet linked, stored as shared_ptr because shared ownership with input sections
    std::vector<std::shared_ptr<ArchiveModule>> arModuleTable;
    //---------------------------------------------------------------------------
    /// Handles the output file
    OutputManager outputManager;
    //---------------------------------------------------------------------------
    /// Attempts to open the file and determine if it is an object or archive
    bool processFile(CommandLineParser::FileSpecs& fileSpecs);
    //---------------------------------------------------------------------------
    /// Attempts to process the file as an ELF object file, returns true iff successful
    bool processObject(std::shared_ptr<FileMapping> fileMap, std::string& name);
    //---------------------------------------------------------------------------
    /// Attempts to process the file as an archive file, returns true iff successful
    bool processArchive(std::shared_ptr<FileMapping> fileMap, std::string& name);
    //---------------------------------------------------------------------------
    /// Search all unlinked archive modules
    bool archiveSearch();
    //---------------------------------------------------------------------------
    /// Scans relocations of all modules for undefined symbols and determines needed GOT entries
    bool scanRelocations();
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Handles the process of linking, returns 1 in case of an error
    int link(int argc, char** argv);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif