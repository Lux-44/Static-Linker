#include "lib/SectionTable.hpp"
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
bool SectionTable::addSection(Section& section, std::string_view sectionName)
// Adds the section, returns false on incompatible flags
{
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
    size_t size{outputSections.size()};
    for (auto& it : outputSections) {
        size += it.first.size();
    }
    return size;
}
//---------------------------------------------------------------------------
void SectionTable::sortSections()
// Sorts and groups the sections depending on their flags
{
    std::vector<std::string_view> names;
    for (auto& it : sectionFlags) {
        names.push_back(it.first);
    }

    std::vector<std::string_view> alloc;
    std::vector<std::string_view> noAlloc;
    sortByFlag(names, noAlloc, alloc, SHF_ALLOC);

    std::vector<std::string_view> noWrite;
    std::vector<std::string_view> write;
    sortByFlag(alloc, noWrite, write, SHF_WRITE);

    std::vector<std::string_view> exec;
    sortByFlag(noWrite, orderedSections, exec, SHF_EXECINSTR);

    // alloc without exec or write -> alloc with exec -> alloc with write -> no alloc
    orderedSections.insert(orderedSections.end(), exec.begin(), exec.end());
    orderedSections.insert(orderedSections.end(), write.begin(), write.end());
    orderedSections.insert(orderedSections.end(), noAlloc.begin(), noAlloc.end());
}
//---------------------------------------------------------------------------
void SectionTable::sortByFlag(std::vector<std::string_view>& src, std::vector<std::string_view>& without, std::vector<std::string_view>& with, Elf64_Xword flag)
// Sorts sections in src depending on if they have the flag
{
    for (auto& name : src) {
        if ((sectionFlags[name] & flag) != 0) {
            with.push_back(name);
        } else {
            without.push_back(name);
        }
    }
}
//---------------------------------------------------------------------------
} // namespace cppld
