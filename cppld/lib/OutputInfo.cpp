#include "lib/OutputInfo.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
void OutputInfo::sortSection(Section& section, std::string_view sectionName) {
    std::string_view substr;
    if (sectionName.size() >= 12 && (substr = sectionName.substr(0, 12)) == ".data.rel.ro") {
        outputSections[substr].emplace_back(std::make_unique<Section>(section));
    } else if (sectionName.size() >= 11 && ((substr = sectionName.substr(0, 11)) == ".bss.rel.ro" || substr == ".init_array" || substr == ".fini_array")) {
        outputSections[substr].emplace_back(std::make_unique<Section>(section));
    } else if (sectionName.size() >= 8 && (substr = sectionName.substr(0, 8)) == ".lrodata") {
        outputSections[substr].emplace_back(std::make_unique<Section>(section));
    } else if (sectionName.size() >= 7 && (substr = sectionName.substr(0, 7)) == ".rodata") {
        outputSections[substr].emplace_back(std::make_unique<Section>(section));
    } else if (sectionName.size() >= 6 && ((substr = sectionName.substr(0, 6)) == ".ldata" || substr == ".tdata")) {
        outputSections[substr].emplace_back(std::make_unique<Section>(section));
    } else if (sectionName.size() >= 5 && ((substr = sectionName.substr(0, 5)) == ".text" || substr == ".lbss" || substr == ".tbss" || substr == ".data")) {
        outputSections[substr].emplace_back(std::make_unique<Section>(section));
    } else if (sectionName.size() >= 4 && (substr = sectionName.substr(0, 4)) == ".bss") {
        outputSections[substr].emplace_back(std::make_unique<Section>(section));
    } else {
        outputSections[sectionName].emplace_back(std::make_unique<Section>(section));
    }
}
//---------------------------------------------------------------------------
} // namespace cppld