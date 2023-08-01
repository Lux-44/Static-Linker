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
    /// The name of the file
    const std::string_view fileName;
    //---------------------------------------------------------------------------
    /// A map of all sections of the file that reach the output file by their original index
    std::unordered_map<size_t, Section> sectionTable;
    //---------------------------------------------------------------------------
    /// The file's symbol table header
    Elf64_Shdr symTabHdr;
    //---------------------------------------------------------------------------
    /// The file's symbol table string table
    Elf64_Shdr strTabHdr;
    //---------------------------------------------------------------------------
    /// The file's section header string table
    // Elf64_Shdr shstrtab;
    //---------------------------------------------------------------------------
    /// The file's rels and relas
    std::vector<Elf64_Shdr> relocations;
    //---------------------------------------------------------------------------
    /// All the symbols referenced in the file
    // TODO what do with locals
    std::vector<SymbolTable::SymbolRef> symTableFile;
    //---------------------------------------------------------------------------
    Module(std::string_view fileName, const FDWrapper&);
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
    bool processSymTab(SymbolTable& globSymTable);
    //---------------------------------------------------------------------------
    ///All the section types which indicate that the section will end up in the output
    static const std::unordered_set<size_t> mergeTypes;
    //---------------------------------------------------------------------------
    ///All the section types which are invalid and produce an error
    static const std::unordered_set<size_t> invalidTypes;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif