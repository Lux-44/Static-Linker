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
    std::vector<Module> moduleTable;
    //---------------------------------------------------------------------------
     /// Stores all global or weak symbols that appear in any input files
    SymbolTable globSymTable;
    //---------------------------------------------------------------------------
    /// Attempts to treat fileName as an ELF object file, returns false if this fails
    bool attemptProcessFile(const std::string& fileName);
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