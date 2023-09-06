#ifndef H_lib_OutputManager
#define H_lib_OutputManager
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/GlobalSymbolTable.hpp"
#include "lib/LocalSymbolTable.hpp"
#include "lib/SectionTable.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Stores and handles the information needed to construct the output file
class OutputManager {
    //---------------------------------------------------------------------------
    /// Writes the shdrs to the file
    void writeShdrs(FDWrapper& outFile);
    //---------------------------------------------------------------------------
    /// Generates and writes the ELF header of the file
    void writeEhdr(FDWrapper& outFile, size_t shoff, std::string& entry);
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Local symbols from all files
    LocalSymbolTable locSymTable;
    //---------------------------------------------------------------------------
    /// Stores all global or weak symbols that appear in any input files
    GlobalSymbolTable globSymTable;
    //---------------------------------------------------------------------------
    /// Handles the input and output sections
    SectionTable sectionTable;
    //---------------------------------------------------------------------------
    /// Storage for the .shstrtab
    std::vector<unsigned char> shstrtab;
    //---------------------------------------------------------------------------
    /// Generates the output section headers, requires information from the symbol tables
    void generateShdrs();
    //---------------------------------------------------------------------------
    /// Adjusts the symbols in the symbol tables after address assignment
    void adjustSymbols();
    //---------------------------------------------------------------------------
    /// Open the output file and write individual components
    bool writeOutputFile(const std::string& fileName, std::string& entry);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif