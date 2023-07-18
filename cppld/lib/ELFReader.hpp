#ifndef H_lib_ELFReader
#define H_lib_ELFReader
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <ar.h>
#include <vector>
#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
class ELFReader {
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    struct SymbolRef {
    };
    //---------------------------------------------------------------------------
    struct SymbolDef {
        enum class Binding {
            WEAK,
            GLOBAL
        };
        enum class Status {
            DEFINED,
            UNDEFINED
        };

        Status status;
        Binding binding;

        std::unordered_map<std::string, std::unique_ptr<SymbolRef>> refs;
    };
    //---------------------------------------------------------------------------
    struct Module {
        const std::string& fileName;
        Elf64_Ehdr* header;

        std::unordered_map<std::string, SymbolRef> globSyms;

        Module(const std::string&, const FDWrapper&, std::unordered_map<std::string, SymbolDef>& globSymTable);
        ~Module();
    };
    //---------------------------------------------------------------------------
    /// Stores all Modules 
    std::vector<Module> moduleTable;
    /// Table of all global/weak symbols found in input files
    std::unordered_map<std::string, SymbolDef> globSymTable;
    /// Attempts to treat fileName as an ELF object file, returns false if this fails
    bool attemptProcessFile(const std::string& fileName);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif