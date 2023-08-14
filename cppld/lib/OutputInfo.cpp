#include "lib/OutputInfo.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace {
//---------------------------------------------------------------------------
bool checkFlags(Elf64_Xword flags)
// Checks if the flags contain any invalid flags and returns false if that is the case
{
    std::vector<size_t> invFlags{SHF_GROUP, SHF_OS_NONCONFORMING};
    for (auto flag : invFlags) {
        if ((flags & flag) != 0) {
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
bool OutputInfo::addSection(Section& section, std::string_view sectionName) {
    if (outputSections.find(sectionName) == outputSections.end()) {
        // If section is not yet in output
        sectionFlags[sectionName] = section.sectionHdr.sh_flags;
        outputSections[sectionName].emplace_back(std::make_shared<Section>(section));
        return true;
    } else if (section.sectionHdr.sh_flags == sectionFlags[sectionName]) {
        // If section is in output and flags match
        outputSections[sectionName].emplace_back(std::make_shared<Section>(section));
        return true;
    } else {
        // Incompatible flags
        // TODO here be error
        return false;
    }
}
//---------------------------------------------------------------------------
bool OutputInfo::sortSection(Section& section) {
    if (checkFlags(section.sectionHdr.sh_flags)) {
        std::string_view substr;
        std::string_view sectionName{section.name};
        if (sectionName.size() >= 12 && (substr = sectionName.substr(0, 12)) == ".data.rel.ro") {
            return addSection(section, substr);
        } else if (sectionName.size() >= 11 && ((substr = sectionName.substr(0, 11)) == ".bss.rel.ro" || substr == ".init_array" || substr == ".fini_array")) {
            return addSection(section, substr);
        } else if (sectionName.size() >= 8 && (substr = sectionName.substr(0, 8)) == ".lrodata") {
            return addSection(section, substr);
        } else if (sectionName.size() >= 7 && (substr = sectionName.substr(0, 7)) == ".rodata") {
            return addSection(section, substr);
        } else if (sectionName.size() >= 6 && ((substr = sectionName.substr(0, 6)) == ".ldata" || substr == ".tdata")) {
            return addSection(section, substr);
        } else if (sectionName.size() >= 5 && ((substr = sectionName.substr(0, 5)) == ".text" || substr == ".lbss" || substr == ".tbss" || substr == ".data")) {
            return addSection(section, substr);
        } else if (sectionName.size() >= 4 && (substr = sectionName.substr(0, 4)) == ".bss") {
            return addSection(section, substr);
        } else {
            // Unrecognized section
            return addSection(section, sectionName);
        }
    } else {
        // Invalid flags
        // TODO here be error
        return false;
    }
}
//---------------------------------------------------------------------------
} // namespace cppld