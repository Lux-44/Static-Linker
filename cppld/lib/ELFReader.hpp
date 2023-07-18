#ifndef H_lib_ELFReader
#define H_lib_ELFReader
//---------------------------------------------------------------------------
#include "lib/Module.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
class ELFReader {
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Stores all Modules
    std::vector<Module> moduleTable;
    /// Table of all global/weak symbols found in input files
    SymbolTable globSymTable;
    /// Attempts to treat fileName as an ELF object file, returns false if this fails
    bool attemptProcessFile(const std::string& fileName);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif