#include "lib/SectionTable.hpp"
#include <cassert>
#include <iostream>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace { // Helper functions
//---------------------------------------------------------------------------
bool checkFlags(Elf64_Xword flags)
// Checks if the flags contain any invalid flags and returns false if that is the case
{
    std::vector<size_t> invFlags{SHF_OS_NONCONFORMING, SHF_COMPRESSED};
    for (auto& flag : invFlags) {
        if ((flags & flag) != 0) {
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
bool SectionTable::addInputSection(std::shared_ptr<InputSection>& section, std::string& sectionName)
// Adds the section, returns false on incompatible flags
{
    // Group is ignored and thus stripped away
    Elf64_Xword flagStrip = ~SHF_GROUP;
    section->sectionHdr.sh_flags &= flagStrip;
    // Create new SectionInfo
    if (!sectionMapping.contains(sectionName)) {
        // Check if entry size 1 in case of string
        //TODO temporarily disabled
        /*if ((section->sectionHdr.sh_flags & SHF_MERGE) != 0 && (section->sectionHdr.sh_flags & SHF_STRINGS) != 0 && section->sectionHdr.sh_entsize != 1) {
            std::cerr << "ERROR: string sections with character size " << section->sectionHdr.sh_entsize << " is not supported, cannot merge section " << sectionName << std::endl;
            return false;
        }*/
        sectionMapping[sectionName] = OutputSection{section->sectionHdr.sh_flags, section->sectionHdr.sh_type};
        sectionMapping[sectionName].inSects.push_back(section);
        return true;
    } else if ((section->sectionHdr.sh_flags | SHF_MERGE | SHF_STRINGS) == (sectionMapping[sectionName].flags | SHF_MERGE | SHF_STRINGS)) {
        // Flags have to match, ignoring differences w.r.t. SHF_MERGE and SHF_STRINGS for now
        // Check if entry size 1 in case of string
        //TODO temporarily disabled
        /*if ((section->sectionHdr.sh_flags & SHF_MERGE) != 0 && (section->sectionHdr.sh_flags & SHF_STRINGS) != 0 && section->sectionHdr.sh_entsize != 1) {
            std::cerr << "ERROR: string sections with character size " << section->sectionHdr.sh_entsize << " is not supported, cannot merge section " << sectionName << std::endl;
            return false;
        }*/
        sectionMapping[sectionName].inSects.push_back(section);
        sectionMapping[sectionName].flags &= section->sectionHdr.sh_flags;
        return true;
    } else {
        // Incompatible flags
        std::cerr << "ERROR: incompatible flags " << std::hex << section->sectionHdr.sh_flags << " and " << sectionMapping[sectionName].flags << " in section " << sectionName << std::endl;
        return false;
    }
}
//---------------------------------------------------------------------------
void SectionTable::assignLoadSegment(Elf64_Addr& vaddr, OutputSegment& segment, Elf64_Addr& offset)
// Assigns addresses, offsets, and sizes to a PT_LOAD segment
{
    Elf64_Addr tmpVaddr{vaddr};
    Elf64_Addr tmpOffset{offset};

    // Increase vaddr to next page border
    if (segment.phdr.p_align != 0 && vaddr % segment.phdr.p_align != 0) {
        vaddr += segment.phdr.p_align - (vaddr % segment.phdr.p_align);
    }
    // Increase offset so it is properly aligned with vaddr
    if (segment.phdr.p_align != 0 && offset % segment.phdr.p_align != 0) {
        offset += segment.phdr.p_align - offset % segment.phdr.p_align;
        //  offset=vaddr-initVaddr;
    }

    segment.phdr.p_offset = offset;
    segment.phdr.p_vaddr = vaddr;
    segment.phdr.p_paddr = vaddr;

    assignSectionsLoad(vaddr, segment.sections, offset);
    // File size is difference in offsets
    segment.phdr.p_filesz = offset - segment.phdr.p_offset;
    // Mem size is difference in vaddrs
    segment.phdr.p_memsz = vaddr - segment.phdr.p_vaddr;
    // Empty segments are ignored for adressing
    if (segment.phdr.p_memsz == 0) {
        vaddr = tmpVaddr;
        offset = tmpOffset;
        segment.phdr.p_offset = 0;
        segment.phdr.p_vaddr = 0;
        segment.phdr.p_paddr = 0;
    }
}
//---------------------------------------------------------------------------
void SectionTable::assignSectionsNoLoad(const std::vector<std::string>& sections, Elf64_Addr& offset)
// Assigns offsets to a vector of sections
{
    for (auto& it : sections) {
        Elf64_Shdr& sHdr{outputShdrs[it]};
        // Empty sections are ignored for adressing
        if (sHdr.sh_size == 0) {
            continue;
        }
        // Check if offset aligned
        if (sHdr.sh_addralign != 0 && offset % sHdr.sh_addralign != 0) {
            // If not, increase both vaddr and offset
            auto incr{sHdr.sh_addralign - (offset % sHdr.sh_addralign)};
            offset += incr;
        }

        sHdr.sh_offset = offset;
        // NOBITS do not occupy space in file
        if (sHdr.sh_type != SHT_NOBITS) {
            offset += sHdr.sh_size;
        }
    }
}
//---------------------------------------------------------------------------
void SectionTable::assignSectionsLoad(Elf64_Addr& vaddr, const std::vector<std::string>& sections, Elf64_Addr& offset)
// Assigns addresses and offsets to a vector of sections
{
    for (auto& it : sections) {
        Elf64_Shdr& sHdr{outputShdrs[it]};

        // Empty sections are ignored for adressing
        if (sHdr.sh_size == 0) {
            continue;
        }
        // Check if vaddr == 0 mod align
        if (sHdr.sh_addralign != 0 && vaddr % sHdr.sh_addralign != 0) {
            vaddr += sHdr.sh_addralign - (vaddr % sHdr.sh_addralign);
        }
        //TODO do we need alignment between vaddr and offset?
        // Check if offset == 0 mod align
        if (sHdr.sh_addralign != 0 && offset % sHdr.sh_addralign != 0) {
            offset += sHdr.sh_addralign - (offset % sHdr.sh_addralign);
        }

        // Assign vaddr and offset
        sHdr.sh_addr = vaddr;
        sHdr.sh_offset = offset;
        // TLS & NOBITS does not occupy virtual memory
        if (!(sHdr.sh_type == SHT_NOBITS && (sHdr.sh_flags & SHF_TLS) != 0)) {
            vaddr += sHdr.sh_size;
        }
        // NOBITS do not occupy space in file
        if (sHdr.sh_type != SHT_NOBITS) {
            offset += sHdr.sh_size;
        }
    }
}
//---------------------------------------------------------------------------
bool SectionTable::sortInputSection(std::shared_ptr<InputSection>& section, std::string_view sectionName)
// Adds the section, returns false in case of incompatible or invalid flags
{
    if (checkFlags(section->sectionHdr.sh_flags)) {
        std::vector<std::string> prefixes{
            ".data.rel.ro", ".bss.rel.ro", ".init_array", ".fini_array", ".lrodata",
            ".rodata", ".ldata", ".tdata", ".text", ".lbss", ".tbss", ".data", ".bss"};
        for (auto& prefix : prefixes) {
            if (sectionName.starts_with(prefix)) {
                return addInputSection(section, prefix);
            }
        }
        // Unrecognized section
        auto name = std::string{sectionName};
        return addInputSection(section, name);
    } else {
        // Invalid flags
        std::cerr << "ERROR: invalid flags in section " << sectionName << std::endl;
        return false;
    }
}
//---------------------------------------------------------------------------
size_t SectionTable::getShStrTabSize()
// Returns the size of the string table needed for this section header table in byte (missing first null byte)
{
    // Number of names for null bytes + sum over name bytes
    size_t size{sectionMapping.size()};
    for (auto& it : sectionMapping) {
        size += it.first.size();
    }
    return size;
}
//---------------------------------------------------------------------------
void SectionTable::groupSections()
// Sorts and groups the input sections depending on their flags
{
    for (auto& it : sectionMapping) {
        if ((it.second.flags & SHF_TLS) != 0) {
            tlsSections.push_back(it.first);
        } else if ((it.second.flags & SHF_ALLOC) != 0) {
            if ((it.second.flags & SHF_WRITE) != 0) {
                dataSections.push_back(it.first);
            } else if ((it.second.flags & SHF_EXECINSTR) != 0) {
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
bool SectionTable::addOutputShdr(std::string& name, std::vector<unsigned char>& shstrtab)
// Adds a single output Shdr taking necessary info from the corresponding input section
{
    // Determine size and alignment
    if (!sectionMapping[name].iterateInputSections(name, outputShdrs.size())) {
        return false;
    }

    outputShdrs[name] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), sectionMapping[name].type,
                                   sectionMapping[name].flags, 0, 0, sectionMapping[name].size, 0, 0, sectionMapping[name].align, 0};
    for (auto& ch : name) {
        shstrtab.push_back(ch);
    }
    shstrtab.push_back('\0');
    return true;
}
//---------------------------------------------------------------------------
void SectionTable::generatePhdrs()
// Generates the needed program headers (missing offset, vaddr, paddr, filesz, memsz)
{
    phdrNum = 3;
    // R PHDR segment (always needed)
    pHdrs[0] = OutputSegment{Elf64_Phdr{PT_PHDR, PF_R, 0, 0, 0, 0, 0, alignof(Elf64_Phdr)}};
    pHdrs[1] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R, 0, 0, 0, 0, 0, pageSize}};

    // R LOAD segment, includes elf header and program headers (always needed)
    if (!rOnlySections.empty()) {
        pHdrs[2] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R, 0, 0, 0, 0, 0, pageSize}, rOnlySections};
        ++phdrNum;
    }
    // RE LOAD segment, text
    if (!textSections.empty()) {
        pHdrs[3] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R | PF_X, 0, 0, 0, 0, 0, pageSize}, textSections};
        ++phdrNum;
    }
    // RW LOAD segment, data, includes tls and .got
    if (!(dataSections.empty() && tlsSections.empty() && globOffTable.gotRelIndex.empty())) {
        // GOT section needs separate writing and is thus handled independently
        std::vector<std::string> tlsdata = tlsSections;
        tlsdata.insert(tlsdata.end(), dataSections.begin(), dataSections.end());

        pHdrs[4] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R | PF_W, 0, 0, 0, 0, 0, pageSize}, tlsdata};
        ++phdrNum;
    }
    // R TLS segment
    if (!tlsSections.empty()) {
        pHdrs[5] = OutputSegment{Elf64_Phdr{PT_TLS, PF_R, 0, 0, 0, 0, 0, 0}, tlsSections};
        ++phdrNum;
    }
    // RW GNU_STACK segment (offset, vaddr, paddr, filesize, memsize  = 0) (always needed)
    pHdrs[6] = OutputSegment{Elf64_Phdr{PT_GNU_STACK, PF_R | PF_W, 0, 0, 0, 0, 0, 0x10}};
}
/*void SectionTable::generatePhdrs()
// Generates the needed program headers (missing offset, vaddr, paddr, filesz, memsz)
{
    phdrNum = 3;
    // R PHDR segment (always needed)
    pHdrs[0] = OutputSegment{Elf64_Phdr{PT_PHDR, PF_R, 0, 0, 0, 0, 0, alignof(Elf64_Phdr)}};
    // R LOAD segment, includes elf header and program headers (always needed)
    pHdrs[1] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R, 0, 0, 0, 0, 0, pageSize}, rOnlySections};
    // RE LOAD segment, text
    if (!textSections.empty()) {
        pHdrs[2] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R | PF_X, 0, 0, 0, 0, 0, pageSize}, textSections};
        ++phdrNum;
    }
    // RW LOAD segment, data, includes tls and .got
    if (!(dataSections.empty() && tlsSections.empty() && globOffTable.gotRelIndex.empty())) {
        // GOT section needs separate writing and is thus handled independently
        std::vector<std::string> tlsdata = tlsSections;
        tlsdata.insert(tlsdata.end(), dataSections.begin(), dataSections.end());
       
        pHdrs[3] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R | PF_W, 0, 0, 0, 0, 0, pageSize}, tlsdata};
        ++phdrNum;
    }
    // R TLS segment
    if (!tlsSections.empty()) {
        pHdrs[4] = OutputSegment{Elf64_Phdr{PT_TLS, PF_R, 0, 0, 0, 0, 0, 0}, tlsSections};
        ++phdrNum;
    }
    // RW GNU_STACK segment (offset, vaddr, paddr, filesize, memsize  = 0) (always needed)
    pHdrs[5] = OutputSegment{Elf64_Phdr{PT_GNU_STACK, PF_R | PF_W, 0, 0, 0, 0, 0, 0x10}};
}*/
//---------------------------------------------------------------------------
void SectionTable::assignAddresses()
// Assigns addresses, offsets, and sizes to already sorted program and section headers
{
    // Current vaddr
    Elf64_Addr vaddr{initVaddr};
    // Current offset in file
    Elf64_Off offset{0};

    // First segment is always PHDR
    pHdrs[0].phdr.p_offset = sizeof(Elf64_Ehdr);
    pHdrs[0].phdr.p_vaddr = vaddr + sizeof(Elf64_Ehdr);
    pHdrs[0].phdr.p_paddr = pHdrs[0].phdr.p_vaddr;
    pHdrs[0].phdr.p_filesz = phdrNum * sizeof(Elf64_Phdr);
    pHdrs[0].phdr.p_memsz = pHdrs[0].phdr.p_filesz;

    // First R LOAD needs to cover ehdr and phdrs, correct segment sizes, offset, and vaddr manually
    pHdrs[1].phdr.p_offset = 0;
    pHdrs[1].phdr.p_vaddr = initVaddr;
    pHdrs[1].phdr.p_paddr = initVaddr;
    pHdrs[1].phdr.p_filesz = sizeof(Elf64_Ehdr) + phdrNum * sizeof(Elf64_Phdr);
    pHdrs[1].phdr.p_memsz = sizeof(Elf64_Ehdr) + phdrNum * sizeof(Elf64_Phdr);

    // Before first section of first normal LOAD segment increase offset and vaddr
    vaddr += sizeof(Elf64_Ehdr) + sizeof(Elf64_Phdr) * phdrNum;
    offset += sizeof(Elf64_Ehdr) + sizeof(Elf64_Phdr) * phdrNum;

    // The R, RE, and RW segments may be empty but otherwise get processed normally
    for (size_t i{2}; i < 5; ++i) {
        if (pHdrs[i].phdr.p_type == PT_LOAD) {
            assignLoadSegment(vaddr, pHdrs[i], offset);
        }
    }
    // Check if there is a .got section to process
    if (!globOffTable.gotRelIndex.empty()) {
        std::cout << "hi I assign got offsets" << std::endl;
        assignSectionsLoad(vaddr, std::vector<std::string>{".got"}, offset);
        //Adjust sizes of the segment
        pHdrs[4].phdr.p_filesz = offset - pHdrs[4].phdr.p_offset;
        pHdrs[4].phdr.p_memsz = vaddr - pHdrs[4].phdr.p_vaddr;
    }

    // If a TLS segment exists, it receives the same vaddr and offset as the RW segment where the TLS sections are placed
    if (pHdrs[5].phdr.p_type == PT_TLS) {
        std::cout << "generating TLS" << std::endl;
        pHdrs[5].phdr.p_offset = pHdrs[4].phdr.p_offset;
        pHdrs[5].phdr.p_vaddr = pHdrs[4].phdr.p_vaddr;
        pHdrs[5].phdr.p_paddr = pHdrs[4].phdr.p_paddr;

        pHdrs[5].phdr.p_memsz = outputShdrs[tlsSections.back()].sh_addr;
        if (outputShdrs[tlsSections.back()].sh_type != SHT_NOBITS) {
            pHdrs[5].phdr.p_memsz += outputShdrs[tlsSections.back()].sh_size;
        }
        pHdrs[5].phdr.p_filesz = outputShdrs[tlsSections.back()].sh_offset + outputShdrs[tlsSections.back()].sh_size;

        /* for (auto& it : tlsSections) {
            pHdrs[5].phdr.p_memsz += outputShdrs[it].sh_size;
            if (outputShdrs[it].sh_type != SHT_NOBITS) {
                pHdrs[5].phdr.p_filesz += outputShdrs[it].sh_size;
            }
        }
        */
    }
    // Process the sections not covered by any segment
    assignSectionsNoLoad(noAllocSections, offset);
    // Process symtab and strtabs
    assignSectionsNoLoad(std::vector<std::string>{".symtab", ".strtab", ".shstrtab"}, offset);
}
/*void SectionTable::assignAddresses()
// Assigns addresses, offsets, and sizes to already sorted program and section headers
{
    // Current vaddr
    Elf64_Addr vaddr{initVaddr};
    // Current offset in file
    Elf64_Off offset{0};

    // First segment is always PHDR
    pHdrs[0].phdr.p_offset = sizeof(Elf64_Ehdr);
    pHdrs[0].phdr.p_vaddr = vaddr + sizeof(Elf64_Ehdr);
    pHdrs[0].phdr.p_paddr = pHdrs[0].phdr.p_vaddr;
    pHdrs[0].phdr.p_filesz = phdrNum * sizeof(Elf64_Phdr);
    pHdrs[0].phdr.p_memsz = pHdrs[0].phdr.p_filesz;

    // Before first section of first LOAD segment increase offset and vaddr
    vaddr += sizeof(Elf64_Ehdr) + sizeof(Elf64_Phdr) * phdrNum;
    auto tmpVaddr{vaddr};
    offset += sizeof(Elf64_Ehdr) + sizeof(Elf64_Phdr) * phdrNum;
    auto tmpOffset{offset};
    assignLoadSegment(vaddr, pHdrs[1], offset);

    // First R LOAD needs to include ehdr and phdrs, correct segment sizes, offset, and vaddr manually
    pHdrs[1].phdr.p_filesz += (pHdrs[1].phdr.p_offset != 0) ? pHdrs[1].phdr.p_offset : tmpOffset;
    // Difference in assignment depending on if the segment is empty or not
    pHdrs[1].phdr.p_memsz += (pHdrs[1].phdr.p_vaddr != 0) ? pHdrs[1].phdr.p_vaddr - initVaddr : tmpVaddr - initVaddr;
    pHdrs[1].phdr.p_vaddr = initVaddr;
    pHdrs[1].phdr.p_paddr = initVaddr;
    pHdrs[1].phdr.p_offset = 0;

    // The RE and RW segments may be empty but otherwise get processed normally
    for (size_t i{2}; i < 4; ++i) {
        if (pHdrs[i].phdr.p_type == PT_LOAD) {
            assignLoadSegment(vaddr, pHdrs[i], offset);
        }
    }
    // Check if there is a .got section to process
    if (!globOffTable.gotRelIndex.empty()) {
        std::cout << "hi I assign got offsets" << std::endl;
        assignSectionsLoad(vaddr, std::vector<std::string>{".got"}, offset);
        //Adjust sizes of the segment
        pHdrs[3].phdr.p_filesz = offset - pHdrs[3].phdr.p_offset;
        pHdrs[3].phdr.p_memsz = vaddr - pHdrs[3].phdr.p_vaddr;
    }

    // If a TLS segment exists, it receives the same vaddr and offset as the RW segment where the TLS sections are placed
    if (pHdrs[4].phdr.p_type == PT_TLS) {
        std::cout << "generating TLS" << std::endl;
        pHdrs[4].phdr.p_offset = pHdrs[3].phdr.p_offset;
        pHdrs[4].phdr.p_vaddr = pHdrs[3].phdr.p_vaddr;
        pHdrs[4].phdr.p_paddr = pHdrs[3].phdr.p_paddr;
        // memsz is sum of section sizes
        // filesz is memsz without NOBITS
        for (auto& it : tlsSections) {
            pHdrs[4].phdr.p_memsz += outputShdrs[it].sh_size;
            if (outputShdrs[it].sh_type != SHT_NOBITS) {
                pHdrs[4].phdr.p_filesz += outputShdrs[it].sh_size;
            }
        }
    }
    // Process the sections not covered by any segment
    assignSectionsNoLoad(noAllocSections, offset);
    // Process symtab and strtabs
    assignSectionsNoLoad(std::vector<std::string>{".symtab", ".strtab", ".shstrtab"}, offset);
}*/
//TODO it seems NOBITS get addr from next not prev, determine if difference
//---------------------------------------------------------------------------
bool SectionTable::writeOutputSection(FDWrapper& outFile, std::string& name)
// Writes a single output section to the file
{
    Elf64_Shdr& shdr{outputShdrs[name]};
    // If NOBITS, do not write
    if (shdr.sh_type == SHT_NOBITS) {
        return true;
    }
    if (globOffTable.gotRelIndex.empty()) {
        return sectionMapping[name].writeOutput(outFile, shdr, globOffTable, 0);
    } else {
        return sectionMapping[name].writeOutput(outFile, shdr, globOffTable, outputShdrs[".got"].sh_offset);
    }
}
//---------------------------------------------------------------------------
void SectionTable::writeShdrs(FDWrapper& outFile)
// Writes the shdrs to the file
{
    //Elf64_Shdr nullShdr{0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0};
    assert(outputShdrs.contains(""));
    //write(outFile.fd, &nullShdr, sizeof(Elf64_Shdr));
    write(outFile.fd, &outputShdrs[""], sizeof(Elf64_Shdr));
    for (auto& name : rOnlySections) {
        write(outFile.fd, &outputShdrs[name], sizeof(Elf64_Shdr));
    }
    for (auto& name : textSections) {
        write(outFile.fd, &outputShdrs[name], sizeof(Elf64_Shdr));
    }
    for (auto& name : tlsSections) {
        write(outFile.fd, &outputShdrs[name], sizeof(Elf64_Shdr));
    }
    for (auto& name : dataSections) {
        write(outFile.fd, &outputShdrs[name], sizeof(Elf64_Shdr));
    }
    if (outputShdrs.contains(".got")) {
        write(outFile.fd, &outputShdrs[".got"], sizeof(Elf64_Shdr));
    }
    for (auto& name : noAllocSections) {
        write(outFile.fd, &outputShdrs[name], sizeof(Elf64_Shdr));
    }
    assert((outputShdrs.contains(".symtab")) && "No shdr .symtab found");
    write(outFile.fd, &outputShdrs[".symtab"], sizeof(Elf64_Shdr));
    assert((outputShdrs.contains(".strtab")) && "No shdr .strtab found");
    write(outFile.fd, &outputShdrs[".strtab"], sizeof(Elf64_Shdr));
    assert((outputShdrs.contains(".shstrtab")) && "No shdr .shstrtab found");
    write(outFile.fd, &outputShdrs[".shstrtab"], sizeof(Elf64_Shdr));
}
//---------------------------------------------------------------------------
} // namespace cppld
