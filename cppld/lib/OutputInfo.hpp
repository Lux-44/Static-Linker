#ifndef H_lib_OutputInfo
#define H_lib_OutputInfo
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/SectionTable.hpp"
#include "lib/SymbolTable.hpp"
#include "lib/TempMemory.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Stores and handles the information needed to construct the output file
struct OutputInfo {
    //---------------------------------------------------------------------------
    /// Allocated output sections
    //TempMemory<Elf64_Sym> symtab;
    //TempMemory<unsigned char> strtab;
    //TempMemory<unsigned char> shstrtab;
    //---------------------------------------------------------------------------
    /// Local symbols from all files
    LocalSymbolTable locSymTable;
    //---------------------------------------------------------------------------
    /// Stores all global or weak symbols that appear in any input files
    GlobalSymbolTable globSymTable;
    //---------------------------------------------------------------------------
    SectionTable sectionTable;
    //---------------------------------------------------------------------------
    void allocateTables();
    //---------------------------------------------------------------------------
    /// Generates the output section headers, requires information from the symbol tables
    void generateShdrs();
    //---------------------------------------------------------------------------
    /// Open the output file and write individual components
    void writeOutputFile(const std::string& fileName);
    //---------------------------------------------------------------------------
    /// Generates and writes the ELF header of the file
    void writeOutHdr(FDWrapper& outFile);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif