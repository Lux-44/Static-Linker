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
    /// Names of additional libraries
    std::vector<std::string> addLibraries;
    //---------------------------------------------------------------------------
    /// Stores all Modules
    //TODO do I need this actually
    std::vector<Module> moduleTable;
    //---------------------------------------------------------------------------
    /// Wraps information needed to create the output file
    OutputInfo outputInfo;
    //---------------------------------------------------------------------------
    /// Attempts to process the input file, returns false if this fails
    bool attemptProcessFile(const std::string& fileName);
    //---------------------------------------------------------------------------
    bool archiveSearch();
    //---------------------------------------------------------------------------
    /// Scans relocations of all modules for undefined symbols and determines needed GOT entries
    void scanRelocations();
    //---------------------------------------------------------------------------
    void generatePhdrs();
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    void link(std::vector<std::string_view>&);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif