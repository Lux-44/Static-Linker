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
SectionTable::SectSizeAlign SectionTable::iterateInputSections(std::string_view sectionName)
// Sums over the input section sizes to return the size and alignment of an output section
{
    SectSizeAlign info{0, 0};
    for (auto& it : inputSections[sectionName]) {
        info.size += it->sectionHdr.sh_size;
        if (it->sectionHdr.sh_addralign > info.align) {
            info.align = it->sectionHdr.sh_addralign;
        }
    }
    return info;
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
void SectionTable::addOutShdr(std::string_view name, Elf64_Word& strTabIndex)
// Adds a single output Shdr taking necessary info from the corresponding input section
{
    // Iterate over input sections to determine size and align
    auto info{iterateInputSections(name)};

    outputShdrs["info"] = Elf64_Shdr{strTabIndex, inputSections[name][0]->sectionHdr.sh_type,
                                     sectionFlags[name], 0, 0, info.size, 0, 0, info.align, 0};
    strTabIndex += (name.size() + 1);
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
void SectionTable::generatePhdrs()
// Generates the needed program headers (missing offset, vaddr, paddr, filesz, memsz)
{
    // R PHDR segment (always needed)
    pHdrs.emplace_back(OutputSegment{std::vector<std::string_view>{}, Elf64_Phdr{PT_PHDR, PF_R, 0, 0, 0, 0, 0, alignof(Elf64_Phdr)}});
    // R LOAD segment, includes elf header and program headers (always needed)
    pHdrs.emplace_back(OutputSegment{rOnlySections, Elf64_Phdr{PT_LOAD, PF_R, 0, 0, 0, 0, 0, 0x1000}});
    // RE LOAD segment, text
    if (!textSections.empty()) {
        pHdrs.emplace_back(OutputSegment{textSections, Elf64_Phdr{PT_LOAD, PF_R & PF_X, 0, 0, 0, 0, 0, 0x1000}});
    }
    // RW LOAD segment, data, includes tls in logic but stored separately here
    if (!(dataSections.empty() && tlsSections.empty())) {
        pHdrs.emplace_back(OutputSegment{dataSections, Elf64_Phdr{PT_LOAD, PF_R & PF_W, 0, 0, 0, 0, 0, 0x1000}});
    }
    // R TLS segment
    if (!tlsSections.empty()) {
        pHdrs.emplace_back(OutputSegment{tlsSections, Elf64_Phdr{PT_TLS, PF_R, 0, 0, 0, 0, 0, 0}});
    }
    // RW GNU_STACK segment (offset, vaddr, paddr, filesize, memsize  = 0) (always needed)
    pHdrs.emplace_back(OutputSegment{std::vector<std::string_view>{}, Elf64_Phdr{PT_GNU_STACK, PF_R & PF_W, 0, 0, 0, 0, 0, 0x10}});
}
//---------------------------------------------------------------------------
void SectionTable::assignAddresses()
// Assigns addresses, offsets, and sizes to already sorted program and section headers
{
    // Current vaddr
    Elf64_Addr vaddr{0x400000};
    // Current offset in file
    Elf64_Off offset{0};

    // First segment is always PHDR
    pHdrs[0].phdr.p_offset = sizeof(Elf64_Ehdr);
    pHdrs[0].phdr.p_vaddr = vaddr + sizeof(Elf64_Ehdr);
    pHdrs[0].phdr.p_paddr = pHdrs[0].phdr.p_vaddr;
    pHdrs[0].phdr.p_filesz = pHdrs.size() * sizeof(Elf64_Phdr);
    pHdrs[0].phdr.p_memsz = pHdrs[0].phdr.p_filesz;

    // for each LOAD segment
    for (size_t i{1}; i < pHdrs.size(); ++i) {
        if (pHdrs[i].phdr.p_type == PT_LOAD) {
            //idk which one it is
            processLoadSegment(pHdrs[i], vaddr, offset);
        } else if (pHdrs[i].phdr.p_type == PT_TLS) {
            // TLS segment reached, gets same offset and vaddr as last RW LOAD (data)
        } else {
            // no TLS segment
            break;
        }
    }
}
//---------------------------------------------------------------------------
void SectionTable::processLoadSegment(OutputSegment& segment, Elf64_Addr& vaddr, Elf64_Addr& offset) {
    // Incfease to next page border
    if (vaddr % segment.phdr.p_align != 0) {
        auto incr{segment.phdr.p_align - (vaddr % segment.phdr.p_align)};
        vaddr += incr;
        offset += incr;
    }
    segment.phdr.p_offset = offset;
    segment.phdr.p_vaddr = vaddr;
    segment.phdr.p_paddr = vaddr;

    Elf64_Xword filesz{0};
    Elf64_Xword memsz{0};
    for (auto& it : segment.sections) {
        // Check if vaddr == 0 mod align
        if (vaddr % outputShdrs[it].sh_addralign != 0) {
            // If not, increase both vaddr and offset
            auto incr{outputShdrs[it].sh_addralign - (vaddr % outputShdrs[it].sh_addralign)};
            vaddr += incr;
            offset += incr;
        }
        // Assign vaddr and offset
        outputShdrs[it].sh_addr = vaddr;
        outputShdrs[it].sh_offset = offset;
        // TLS & NOBITS does not occupy virtual memory
        if (!(outputShdrs[it].sh_type == SHT_NOBITS && (outputShdrs[it].sh_flags & SHF_TLS) != 0)) {
            vaddr += outputShdrs[it].sh_size;
            memsz += outputShdrs[it].sh_size;
        }
        // NOBITS do not occupy space in file
        if (outputShdrs[it].sh_type != SHT_NOBITS) {
            offset += outputShdrs[it].sh_size;
            filesz += outputShdrs[it].sh_size;
        }
    }
    segment.phdr.p_filesz = filesz;
    segment.phdr.p_memsz = memsz;
}
//---------------------------------------------------------------------------
} // namespace cppld
