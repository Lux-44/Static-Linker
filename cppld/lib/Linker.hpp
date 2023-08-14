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
    //TODO do I need this actually
    std::vector<std::unique_ptr<Module>> moduleTable;
    //---------------------------------------------------------------------------
    /// Stores all global or weak symbols that appear in any input files
    SymbolTable globSymTable;
    //---------------------------------------------------------------------------
    /// Wraps information needed to create the output file
    OutputInfo outputInfo;
    //---------------------------------------------------------------------------
    /// Attempts to process the input file, returns false if this fails
    bool attemptProcessFile(const std::string& fileName);
    //---------------------------------------------------------------------------
    bool archiveSearch();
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