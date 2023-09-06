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
    /// Stores all File Mappings
    std::vector<std::shared_ptr<FileMapping>> fileTable;
    //---------------------------------------------------------------------------
    /// Stores all objects that are linked
    std::vector<std::shared_ptr<Module>> objModuleTable;
    //---------------------------------------------------------------------------
    /// Stores all archive modules that have to be searched
    std::vector<std::shared_ptr<ArchiveModule>> arModuleTable;
    //---------------------------------------------------------------------------
    /// Wraps information needed to create the output file
    OutputManager outputManager;
    //---------------------------------------------------------------------------
    /// Attempts to open the file and determine if it is an object or archive
    bool processFile(CommandLineParser::FileSpecs& fileSpecs);
    //---------------------------------------------------------------------------
    /// Attempts to process the file as an ELF object file, returns true iff successful
    bool processObject(std::shared_ptr<FileMapping> fileMap);
    //---------------------------------------------------------------------------
    /// Attempts to process the file as an archive file, returns true iff successful
    bool processArchive(std::shared_ptr<FileMapping> fileMap);
    //---------------------------------------------------------------------------
    bool archiveSearch();
    //---------------------------------------------------------------------------
    /// Scans relocations of all modules for undefined symbols and determines needed GOT entries
    bool scanRelocations();
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Handles the process of linking, catches exceptions and returns -1 in case of an error
    int link(int argc, char** argv);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif