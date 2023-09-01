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
    CommandLineParser::Settings settings;
    //---------------------------------------------------------------------------
    /// Stores all Modules
    std::vector<std::shared_ptr<Module>> moduleTable;
    //std::vector<Module> moduleTable;
    //---------------------------------------------------------------------------
    /// Wraps information needed to create the output file
    OutputInfo outputInfo;
    //---------------------------------------------------------------------------
    /// Attempts to open the file and determine if it is an object or archive
    bool processFile(const std::string& fileName);
    //---------------------------------------------------------------------------
    /// Attempt to process the file as an ELF object file, calls functions that may throw an std::runtime_error
    bool processObject(FDWrapper& file);
    //---------------------------------------------------------------------------
    /// Attempt to process the file as an archive file, calls functions that may throw an std::runtime_error
    bool processArchive(FDWrapper& file);
    //---------------------------------------------------------------------------
    bool archiveSearch();
    //---------------------------------------------------------------------------
    /// Scans relocations of all modules for undefined symbols and determines needed GOT entries
    bool scanRelocations();
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Handles the process of linking, catches exceptions and returns -1 in case of an error
    int link(std::vector<std::string_view>&);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif