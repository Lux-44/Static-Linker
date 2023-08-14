#ifndef H_lib_OutputInfo
#define H_lib_OutputInfo
//---------------------------------------------------------------------------
#include "lib/Section.hpp"
#include <memory>
#include <string_view>
#include <unordered_map>
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
class OutputInfo {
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
    /// Local symbols from all files
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Sorts the string into a section, returns false in case of incompatible or invalid flags
    bool sortSection(Section& section);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif