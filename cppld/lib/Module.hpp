#ifndef H_lib_Module
#define H_lib_Module
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/InputSection.hpp"
#include "lib/OutputInfo.hpp"
#include "lib/SymbolTable.hpp"
#include "lib/TempMemory.hpp"
#include <unordered_set>
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
struct Module : public std::enable_shared_from_this<Module> {
    //---------------------------------------------------------------------------
    /// The mapped memory of the file
    void* map;
    //---------------------------------------------------------------------------
    /// The size of the mapped memory
    size_t mapSize;
    //---------------------------------------------------------------------------
    /// A map of all sections of the file that reach the output file by their original index
    std::unordered_map<size_t, std::shared_ptr<InputSection>> sections;
    //---------------------------------------------------------------------------
    /// The file's symbol table header
    Elf64_Shdr symTabHdr;
    //---------------------------------------------------------------------------
    /// The file's symbol table string table
    Elf64_Shdr strTabHdr;
    //---------------------------------------------------------------------------
    /// The file's relocation sections
    std::vector<Elf64_Shdr> relocSections;
    //---------------------------------------------------------------------------
    /// Mapping of symbol index to name, needed for relocations
    std::unordered_map<Elf64_Xword, std::string> symbolNames;
    //---------------------------------------------------------------------------
    /// Stores symbol refs as map name shared_ptrs to symboldefs
    std::unordered_map<std::string, std::shared_ptr<SymbolTable::SymbolDef>> symbolRefs;
    //---------------------------------------------------------------------------
    /// Performs a mapping of the file content and verifies the validity of header attributes, throws an std::runtime_error if this fails
    Module(const FDWrapper& file);
    //---------------------------------------------------------------------------
    /// Unmaps the mapping
    ~Module();
    //---------------------------------------------------------------------------
    Module(Module&&) noexcept = delete;
    //---------------------------------------------------------------------------
    Module& operator=(Module&& other) noexcept = delete;
    //---------------------------------------------------------------------------
    Module(const Module&) = delete;
    //---------------------------------------------------------------------------
    Module& operator=(const Module&) = delete;
    //---------------------------------------------------------------------------
    /// Processes the section header table and extracts individual sections, calls functions which may throw an std::runtime_error
    bool processSectionHdrTab(OutputInfo& outputInfo);
    //---------------------------------------------------------------------------
    /// Attempts to process the symbol table, calls functions calls functions which may throw an std::runtime_error
    bool processSymTab(OutputInfo& outputInfo);
    /// Processes the local symbols
    bool processLocalSyms(OutputInfo& outputInfo, char* strTab, TempMemory<Elf64_Sym>& symTab);
    /// Processes the weak and global symbols
    bool processGlobalSyms(OutputInfo& outputInfo, char* strTab, TempMemory<Elf64_Sym>& symTab);
    //---------------------------------------------------------------------------
    /// Scans relocations for undefined symbols and determines needed GOT entries, calls functions which may throw an std::runtime_error
    void scanRelocations(OutputInfo& outputInfo);
    void processRelocationSection(OutputInfo& outputInfo, Elf64_Shdr& relocHdr);
    //---------------------------------------------------------------------------
    /// Supported relocation types (without R_X86_64_REX_GOTPCRELX)
    static const std::unordered_set<size_t> supportedRelocs;
    //---------------------------------------------------------------------------
    /// All the section types which indicate that the section will end up in the output
    static const std::unordered_set<size_t> supportedTypes;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif