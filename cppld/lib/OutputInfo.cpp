#include "lib/OutputInfo.hpp"
#include <lib/TempMemory.hpp>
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
bool OutputInfo::SectionTable::addSection(Section& section, std::string_view sectionName) {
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
bool OutputInfo::SectionTable::sortSection(Section& section)
// Sorts the string into a section, returns false in case of incompatible or invalid flags
{
    if (checkFlags(section.sectionHdr.sh_flags)) {
        std::string_view sectionName{section.name};
        std::vector<std::string_view> prefixes{
            ".data.rel.ro", ".bss.rel.ro", ".init_array", ".fini_array", ".lrodata",
            ".rodata", ".ldata", ".tdata", ".text", ".lbss", ".tbss", ".data", ".bss"};
        for (auto prefix : prefixes) {
            if (sectionName.starts_with(prefix)) {
                return addSection(section, prefix);
            }
        }
        // Unrecognized section
        return addSection(section, sectionName);
    } else {
        // Invalid flags
        // TODO here be error
        return false;
    }
}
//---------------------------------------------------------------------------
size_t OutputInfo::SectionTable::getShStrTabSize()
// Returns the size of the string table needed for this section header table in byte (missing first null byte)
{
    // Number of names for null bytes + sum over name bytes
    size_t size{outputSections.size()};
    for (auto& it : outputSections) {
        size += it.first.size();
    }
    return size;
}
//---------------------------------------------------------------------------
void OutputInfo::allocateTables() {
    // Allocate temporary memory for smytab, strtab, shstrtab
    symtab = TempMemory<Elf64_Sym>{locSymTable.getSymTabSize() + globSymTable.getSymTabSize()};
    // Extra byte for first null byte
    strtab = TempMemory<unsigned char>{1 + locSymTable.getStrTabSize() + globSymTable.getStrTabSize()};
    // Extra byte for first null byte
    shstrtab = TempMemory<unsigned char>{1 + sectionTable.getShStrTabSize()};
}
//---------------------------------------------------------------------------
} // namespace cppld