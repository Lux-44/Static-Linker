#ifndef H_lib_SectionTable
#define H_lib_SectionTable
//---------------------------------------------------------------------------
#include "lib/Section.hpp"
#include <unordered_map>
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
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
    /// Ordered vector of sections
    std::vector<std::pair<std::string_view, std::vector<std::shared_ptr<Section>>>> orderedSections;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Adds the section, returns false in case of incompatible or invalid flags
    bool tryInsertSection(Section& section);
    //---------------------------------------------------------------------------
    /// Returns the size of the string table needed for this section header table in byte (missing first null byte)
    size_t getShStrTabSize();
    //---------------------------------------------------------------------------
    void sortSections();
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif