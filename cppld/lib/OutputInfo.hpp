#ifndef H_lib_OutputInfo
#define H_lib_OutputInfo
//---------------------------------------------------------------------------
#include "lib/SymbolTable.hpp"
#include <lib/TempMemory.hpp>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <vector>

//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Stores and handles the information needed to construct the output file
struct OutputInfo {
    //---------------------------------------------------------------------------
    /// Handles the output sections
    class SectionTable {
        //---------------------------------------------------------------------------
        /// Mapping of all output section names to the input sections which will end up in them
        /// Has to be shared ptr because shared ownership with symbols
        std::unordered_map<std::string_view, std::vector<std::shared_ptr<Section>>> outputSections;
        //---------------------------------------------------------------------------
        /// Mapping of all output section names to their flags
        std::unordered_map<std::string_view, Elf64_Xword> sectionFlags;
        //---------------------------------------------------------------------------
        /// Adds the section, returns false on incompatible flags
        bool addSection(Section& section, std::string_view sectionName);
        //---------------------------------------------------------------------------
        public:
        //---------------------------------------------------------------------------
        /// Sorts the string into a section, returns false in case of incompatible or invalid flags
        bool sortSection(Section& section);
        //---------------------------------------------------------------------------
        /// Returns the size of the string table needed for this section header table in byte (missing first null byte)
        size_t getShStrTabSize();
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    TempMemory<Elf64_Sym> symtab;
    TempMemory<unsigned char> strtab;
    TempMemory<unsigned char> shstrtab;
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
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif