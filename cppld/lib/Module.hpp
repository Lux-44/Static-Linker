#ifndef H_lib_Module
#define H_lib_Module
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/OutputInfo.hpp"
#include "lib/Section.hpp"
#include "lib/SymbolTable.hpp"
#include <unordered_set>
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
struct Module {
    //---------------------------------------------------------------------------
    /// The mapped memory of the file
    void* map;
    //---------------------------------------------------------------------------
    /// The size of the mapped memory
    size_t mapSize;
    //---------------------------------------------------------------------------
    /// A map of all sections of the file that reach the output file by their original index
    std::unordered_map<size_t, std::shared_ptr<Section>> sections;
    //---------------------------------------------------------------------------
    /// The file's symbol table header
    Elf64_Shdr symTabHdr;
    //---------------------------------------------------------------------------
    /// The file's symbol table string table
    Elf64_Shdr strTabHdr;
    //---------------------------------------------------------------------------
    /// The file's relocation sections
    std::vector<RelocationSection> relocSections;
    //---------------------------------------------------------------------------
    Module(const FDWrapper& file, OutputInfo& outputInfo);
    //---------------------------------------------------------------------------
    ~Module();
    //---------------------------------------------------------------------------
    Module(Module&&) noexcept = default;
    //---------------------------------------------------------------------------
    Module& operator=(Module&& other) noexcept = default;
    //---------------------------------------------------------------------------
    Module(const Module&) = delete;
    //---------------------------------------------------------------------------
    Module& operator=(const Module&) = delete;
    //---------------------------------------------------------------------------
    /// Attempts to process the symbol table, returns false in case of an error
    bool processSymTab(OutputInfo& outputInfo);
    //---------------------------------------------------------------------------
    /// Scans relocations for undefined symbols and determines needed GOT entries
    void scanRelocations(OutputInfo& outputInfo);
    //---------------------------------------------------------------------------
    void processRelocationSection(RelocationSection relocSection, OutputInfo& outputInfo);
    //---------------------------------------------------------------------------
    /// All the section types which indicate that the section will end up in the output
    static const std::unordered_set<size_t> mergeTypes;
    //---------------------------------------------------------------------------
    /// Supported relocation types without R_X86_64_REX_GOTPCRELX
    static const std::unordered_set<size_t> supportedRelocs;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif