#ifndef H_lib_Module
#define H_lib_Module
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/FileMapping.hpp"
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
    protected:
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
    /// Processes the local symbols
    virtual bool processLocalSyms(OutputManager& outputManager, char* strTab, TempMemory<Elf64_Sym>& symTab) = 0;
    //---------------------------------------------------------------------------
    /// Processes the weak and global symbols
    virtual bool processGlobalSyms(OutputManager& outputManager, char* strTab, TempMemory<Elf64_Sym>& symTab) = 0;
    //---------------------------------------------------------------------------
    /// Extracts the individual relocations from memory and stores them in the corresponding input section
    virtual bool processRelocationSection(OutputManager& outputManager, Elf64_Shdr& relocHdr) = 0;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    Module() : symTabHdr(Elf64_Shdr{0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0}) {}
    //---------------------------------------------------------------------------
    /// A Module cannot be moved or copied
    Module(Module&&) noexcept = delete;
    Module& operator=(Module&& other) noexcept = delete;
    Module(const Module&) = delete;
    Module& operator=(const Module&) = delete;
    //---------------------------------------------------------------------------
    /// Mapping of symbol index to name, needed for relocations
    std::unordered_map<Elf64_Xword, std::string> symbolNames;
    //---------------------------------------------------------------------------
    /// Stores symbol refs as map name shared_ptrs to symboldefs
    std::unordered_map<std::string, std::shared_ptr<SymbolTable::SymbolDef>> symbolRefs;
    //---------------------------------------------------------------------------
    /// Provides raw pointer access to the mapped memory of this file
    virtual char* accessMap() = 0;
    //---------------------------------------------------------------------------
    /// Processes the section header table and extracts individual sections, calls functions which may throw an std::runtime_error
    virtual bool processSectionHdrTab(OutputManager& outputManager) = 0;
    //---------------------------------------------------------------------------
    /// Attempts to process the symbol table, calls functions calls functions which may throw an std::runtime_error
    virtual bool processSymTab(OutputManager& outputManager) = 0;
    //---------------------------------------------------------------------------
    /// Scans relocations for undefined symbols and determines needed GOT entries, calls functions which may throw an std::runtime_error
    virtual bool scanRelocations(OutputManager& outputManager) = 0;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
class ObjectModule : public Module {
    //---------------------------------------------------------------------------
    /// The mapping of the file
    std::shared_ptr<FileMapping> mapping;
    //---------------------------------------------------------------------------
    protected:
    //---------------------------------------------------------------------------
    /// Processes the local symbols
    bool processLocalSyms(OutputManager& outputManager, char* strTab, TempMemory<Elf64_Sym>& symTab) override;
    //---------------------------------------------------------------------------
    /// Processes the weak and global symbols
    bool processGlobalSyms(OutputManager& outputManager, char* strTab, TempMemory<Elf64_Sym>& symTab) override;
    //---------------------------------------------------------------------------
    /// Extracts the individual relocations from memory and stores them in the corresponding input section
    bool processRelocationSection(OutputManager& outputManager, Elf64_Shdr& relocHdr) override;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    ObjectModule(std::shared_ptr<FileMapping> mapping) : mapping(mapping) {}
    //---------------------------------------------------------------------------
    char* accessMap();
    //---------------------------------------------------------------------------
    /// Processes the section header table and extracts individual sections, calls functions which may throw an std::runtime_error
    bool processSectionHdrTab(OutputManager& outputManager) override;
    //---------------------------------------------------------------------------
    /// Attempts to process the symbol table, calls functions calls functions which may throw an std::runtime_error
    bool processSymTab(OutputManager& outputManager) override;
    //---------------------------------------------------------------------------
    /// Scans relocations for undefined symbols and determines needed GOT entries, calls functions which may throw an std::runtime_error
    bool scanRelocations(OutputManager& outputManager) override;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
class ArchiveModule : public Module {};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif