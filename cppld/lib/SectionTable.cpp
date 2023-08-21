#include "lib/SectionTable.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace {
//---------------------------------------------------------------------------
bool checkFlags(Elf64_Xword flags)
// Checks if the flags contain any invalid flags and returns false if that is the case
{
    std::vector<size_t> invFlags{SHF_GROUP, SHF_OS_NONCONFORMING, SHF_COMPRESSED};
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
bool SectionTable::addSection(Section& section, std::string_view sectionName)
// Adds the section, returns false on incompatible flags
{
    if (inputSections.find(sectionName) == inputSections.end()) {
        // If section is not yet in output
        sectionFlags[sectionName] = section.sectionHdr.sh_flags;
        inputSections[sectionName].emplace_back(std::make_shared<Section>(section));
        return true;
    } else if (section.sectionHdr.sh_flags == sectionFlags[sectionName]) {
        // If section is in output and flags match
        inputSections[sectionName].emplace_back(std::make_shared<Section>(section));
        return true;
    } else {
        // Incompatible flags
        // TODO here be error
        return false;
    }
}
//---------------------------------------------------------------------------
Elf64_Xword SectionTable::getSectionSize(std::string_view sectionName)
// Sums over the input section sizes to determine the size of an output section
{
    (void) sectionName;
    return 0;
}
//---------------------------------------------------------------------------
bool SectionTable::tryInsertSection(Section& section, std::string_view sectionName)
// Adds the section, returns false in case of incompatible or invalid flags
{
    if (checkFlags(section.sectionHdr.sh_flags)) {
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
size_t SectionTable::getShStrTabSize()
// Returns the size of the string table needed for this section header table in byte (missing first null byte)
{
    // Number of names for null bytes + sum over name bytes
    size_t size{inputSections.size()};
    for (auto& it : inputSections) {
        size += it.first.size();
    }
    return size;
}
//---------------------------------------------------------------------------
Elf64_Word SectionTable::getNumberOfSections()
/// Returns the number of sections stored in this table
{
    return inputSections.size();
}
//---------------------------------------------------------------------------
void SectionTable::sortSections()
// Sorts and groups the sections depending on their flags
{
    for (auto& it : sectionFlags) {
        if ((sectionFlags[it.first] & SHF_TLS) != 0) {
            tlsSections.push_back(it.first);
        } else if ((sectionFlags[it.first] & SHF_ALLOC) != 0) {
            if ((sectionFlags[it.first] & SHF_WRITE) != 0) {
                dataSections.push_back(it.first);
            } else if ((sectionFlags[it.first] & SHF_EXECINSTR) != 0) {
                textSections.push_back(it.first);
            } else {
                rOnlySections.push_back(it.first);
            }
        } else {
            noAllocSections.push_back(it.first);
        }
    }
}

//---------------------------------------------------------------------------
void SectionTable::addShdr(std::string_view name, Elf64_Word& strTabIndex) {
    // TODO missing address and offset and address align
    outputShdrs.emplace_back(Elf64_Shdr{strTabIndex, inputSections[name][0]->sectionHdr.sh_type,
                                        sectionFlags[name], 0, 0, getSectionSize(name), 0, 0, 0, 0});
    strTabIndex += (name.size() + 1);
}
//---------------------------------------------------------------------------
} // namespace cppld
