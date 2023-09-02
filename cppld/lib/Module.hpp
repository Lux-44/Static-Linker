#ifndef H_lib_Module
#define H_lib_Module
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/InputSection.hpp"
#include "lib/OutputManager.hpp"
#include "lib/SymbolTable.hpp"
#include "lib/TempMemory.hpp"
#include <unordered_set>
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
class Module : public std::enable_shared_from_this<Module> {
    //---------------------------------------------------------------------------
    /// Processes the local symbols
    bool processLocalSyms(OutputManager& outputManager, char* strTab, TempMemory<Elf64_Sym>& symTab);
    //---------------------------------------------------------------------------
    /// Processes the weak and global symbols
    bool processGlobalSyms(OutputManager& outputManager, char* strTab, TempMemory<Elf64_Sym>& symTab);
    //---------------------------------------------------------------------------
    /// Extracts the individual relocations from memory and stores them in the corresponding input section
    bool processRelocationSection(OutputManager& outputManager, Elf64_Shdr& relocHdr);
    //---------------------------------------------------------------------------
    public:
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
    /// A Module cannot be moved or copied
    Module(Module&&) noexcept = delete;
    Module& operator=(Module&& other) noexcept = delete;
    Module(const Module&) = delete;
    Module& operator=(const Module&) = delete;
    //---------------------------------------------------------------------------
    /// Processes the section header table and extracts individual sections, calls functions which may throw an std::runtime_error
    bool processSectionHdrTab(OutputManager& outputManager);
    //---------------------------------------------------------------------------
    /// Attempts to process the symbol table, calls functions calls functions which may throw an std::runtime_error
    bool processSymTab(OutputManager& outputManager);
    //---------------------------------------------------------------------------
    /// Scans relocations for undefined symbols and determines needed GOT entries, calls functions which may throw an std::runtime_error
    bool scanRelocations(OutputManager& outputManager);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif