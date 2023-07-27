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
    std::unordered_map<std::string_view, std::vector<std::unique_ptr<Section>>> outputSections;
    //---------------------------------------------------------------------------
    void sortSection(Section& section, std::string_view sectionName);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif