#ifndef H_lib_SectionTable
#define H_lib_SectionTable
//---------------------------------------------------------------------------
#include "lib/Section.hpp"
#include <memory>
#include <unordered_map>
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Handles the input sections
class SectionTable {
    //---------------------------------------------------------------------------
    /// Mapping of all output section names to the input sections which will end up in them
    std::unordered_map<std::string_view, std::vector<std::shared_ptr<Section>>> inputSections;
    //---------------------------------------------------------------------------
    /// Mapping of all output section names to their flags
    std::unordered_map<std::string_view, Elf64_Xword> sectionFlags;
    //---------------------------------------------------------------------------
    /// Adds the section, returns false on incompatible flags
    bool addSection(Section& section, std::string_view sectionName);
    //---------------------------------------------------------------------------
    /// Sums over the input section sizes to determine the size of an output section
    Elf64_Xword getSectionSize(std::string_view sectionName);
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// R segment that will also include elf header
    std::vector<std::string_view> rOnlySections;
    /// RE text segment
    std::vector<std::string_view> textSections;
    /// RW data segment (hypothetically RWX would also end up in here)
    std::vector<std::string_view> dataSections;
    /// R segment of sections with SHF_TLS
    std::vector<std::string_view> tlsSections;
    /// sections without alloc flag, likely just .comment
    std::vector<std::string_view> noAllocSections;
    //---------------------------------------------------------------------------
    std::vector<Elf64_Shdr> outputShdrs;
    //---------------------------------------------------------------------------
    /// Adds the section, returns false in case of incompatible or invalid flags
    bool tryInsertSection(Section& section, std::string_view sectionName);
    //---------------------------------------------------------------------------
    /// Returns the size of the string table needed for this section header table in byte (missing first null byte)
    size_t getShStrTabSize();
    //---------------------------------------------------------------------------
    /// Returns the number of sections stored in this table
    Elf64_Word getNumberOfSections();
    //---------------------------------------------------------------------------
    /// Sorts and groups the sections depending on their flags
    void sortSections();
    //---------------------------------------------------------------------------
    void addShdr(std::string_view name, Elf64_Word& strTabIndex);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif