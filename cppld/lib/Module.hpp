#ifndef H_lib_Module
#define H_lib_Module
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/FileMapping.hpp"
#include "lib/GlobalSymbolTable.hpp"
#include "lib/InputSection.hpp"
#include "lib/LocalSymbolTable.hpp"
#include "lib/OutputManager.hpp"
#include "lib/TempMemory.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Represents a module in the linking process (ELF file)
class Module : public std::enable_shared_from_this<Module> {
    //---------------------------------------------------------------------------
    protected:
    //---------------------------------------------------------------------------
    /// A map of all sections of the file that reach the output file by their original index
    std::unordered_map<size_t, std::shared_ptr<InputSection>> sections;
    //---------------------------------------------------------------------------
    /// The section header table in properly aligned memory
    TempMemory<Elf64_Shdr> shdrTab;
    //---------------------------------------------------------------------------
    /// The symbol table in properly aligned memory
    TempMemory<Elf64_Sym> symTab;
    //---------------------------------------------------------------------------
    /// The file's symbol table string table
    Elf64_Shdr strTabHdr;
    //---------------------------------------------------------------------------
    /// The file's relocation sections
    std::vector<Elf64_Shdr> relocSections;
    //---------------------------------------------------------------------------
    /// Processes the local symbols
    bool processLocalSyms(OutputManager& outputManager);
    //---------------------------------------------------------------------------
    /// Processes the weak and global symbols
    bool processGlobalSyms(OutputManager& outputManager);
    //---------------------------------------------------------------------------
    /// Extracts the individual relocations from memory and stores them in the corresponding input section
    bool processRelocationSection(OutputManager& outputManager, Elf64_Shdr& relocHdr);
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// The file's symbol table header
    Elf64_Shdr symTabHdr;
    //---------------------------------------------------------------------------
    /// All symbols the module's symbol table references
    std::unordered_map<Elf64_Xword, std::shared_ptr<SymbolDef>> symbolRefs;
    //---------------------------------------------------------------------------
    Module() : symTabHdr(Elf64_Shdr{0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0}) {}
    //---------------------------------------------------------------------------
    virtual ~Module() = default;
    //---------------------------------------------------------------------------
    /// A Module cannot be moved or copied
    Module(Module&&) noexcept = delete;
    Module& operator=(Module&& other) noexcept = delete;
    Module(const Module&) = delete;
    Module& operator=(const Module&) = delete;
    //---------------------------------------------------------------------------
    /// Provides raw pointer access to the mapped memory of this file
    virtual const char* getRawAccess() = 0;
    //---------------------------------------------------------------------------
    /// Returns the size of this file
    virtual size_t getSize() = 0;
    //---------------------------------------------------------------------------
    /// Copy section header table and symbol table for later use
    bool extractShdrTabSymTab();
    //---------------------------------------------------------------------------
    /// Processes the section header table and extracts individual sections
    bool processShdrTab(OutputManager& outputManager);
    //---------------------------------------------------------------------------
    /// Attempts to process the symbol table
    bool processSymTab(OutputManager& outputManager);
    //---------------------------------------------------------------------------
    /// Scans relocations for undefined symbols and determines needed GOT entries
    bool scanRelocations(OutputManager& outputManager);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
/// Represents a module obtained from an object file
class ObjectModule : public Module {
    //---------------------------------------------------------------------------
    /// The mapping of the file
    std::shared_ptr<FileMapping> mapping;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    ObjectModule(std::shared_ptr<FileMapping>& mapping) : mapping(mapping) {}
    //---------------------------------------------------------------------------
    /// Provides raw pointer access to the memory of this file
    const char* getRawAccess() override;
    //---------------------------------------------------------------------------
    /// Returns the size of this file
    size_t getSize() override;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
/// Represents a module extracted from an archive file
class ArchiveModule : public Module {
    //---------------------------------------------------------------------------
    /// The memory of the file
    TempMemory<char> memory;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    ArchiveModule(TempMemory<char>&& memory) : memory(std::move(memory)) {}
    //---------------------------------------------------------------------------
    /// Scans all the global definitions this module provides, returns true iff it is to be linked
    bool scanArModule(OutputManager& outputManager);
    //---------------------------------------------------------------------------
    /// Provides raw pointer access to the memory of this file
    const char* getRawAccess() override;
    //---------------------------------------------------------------------------
    /// Returns the size of this file
    size_t getSize() override;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif