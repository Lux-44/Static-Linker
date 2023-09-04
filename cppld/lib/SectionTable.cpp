#include "lib/SectionTable.hpp"
#include <iostream>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace { // Helper functions
//---------------------------------------------------------------------------
bool checkFlags(Elf64_Xword flags)
// Checks if the flags contain any invalid flags and returns false if that is the case
{
    std::vector<size_t> invFlags{SHF_GROUP, SHF_OS_NONCONFORMING, SHF_COMPRESSED};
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
    if (!sectionMapping.contains(sectionName)) {
        if ((section->sectionHdr.sh_flags & SHF_MERGE) != 0) {
            // Adding a new merge section
            sectionMapping[sectionName] = MergeSectionInfo{section->sectionHdr.sh_flags, section->sectionHdr.sh_type, section->sectionHdr.sh_entsize};
            sectionMapping[sectionName].inSects.emplace_back(section);
            // Check if entry size 1 in case of string
            if ((section->sectionHdr.sh_flags & SHF_MERGE) != 0 && section->sectionHdr.sh_entsize != 1) {
                std::cerr << "ERROR: string sections with character size " << section->sectionHdr.sh_entsize << " is not supported, cannot merge section " << sectionName << std::endl;
                return false;
            }
        } else {
            // Adding a new section
            sectionMapping[sectionName] = SectionInfo{section->sectionHdr.sh_flags, section->sectionHdr.sh_type};
            sectionMapping[sectionName].inSects.emplace_back(section);
        }
        return true;
    } else if (section->sectionHdr.sh_flags == sectionMapping[sectionName].flags) {
        if ((section->sectionHdr.sh_flags & SHF_MERGE) != 0) {
            // Matching flags guarantees both are merge, if one is strings, the other is also
            // Check if entry sizes match
            if (section->sectionHdr.sh_entsize == static_cast<MergeSectionInfo&>(sectionMapping[sectionName]).entsize) {
                sectionMapping[sectionName].inSects.emplace_back(section);

            } else {
                // Incompatible entry sizes
                std::cerr << "ERROR: incompatible entry sizes in section " << sectionName << std::endl;
                return false;
            }
            // Check if entry size 1 in case of string
            if ((section->sectionHdr.sh_flags & SHF_MERGE) != 0 && section->sectionHdr.sh_entsize != 1) {
                std::cerr << "ERROR: string sections with character size " << section->sectionHdr.sh_entsize << " is not supported, cannot merge section " << sectionName << std::endl;
                return false;
            }
        } else {
            // If section is in output and flags match
            sectionMapping[sectionName].inSects.emplace_back(section);
        }
        return true;
    } else {
        // Incompatible flags
        std::cerr << "ERROR: incompatible flags in section " << sectionName << std::endl;
        return false;
    }
}
//---------------------------------------------------------------------------
void SectionTable::iterateInputSections(std::string& sectionName, size_t index)
// Assigns offset within output section to input sections, returns the size and alignment of the output section
{
    for (auto& it : sectionMapping[sectionName].inSects) {
        if ((sectionMapping[sectionName].flags & SHF_MERGE) != 0) {
            //TODO go through each input section
            //TODO get temp memory for it
            //TODO if not strings, iterate through temp memory at step of entsize
            //TODO if strings, iterate through temp memory at step between null bytes
            //TODO Compare items against stored items
            //TODO leave some record as indication of new location
            //TODO in sect offset not needed
            //TODO in sect padding might be needed
            //TODO size is size of stored items in the end
            //TODO align is updated normally
        } else {
            // Check if padding before input section necessary
            if (it->sectionHdr.sh_addralign != 0 && (sectionMapping[sectionName].size % it->sectionHdr.sh_addralign) != 0) {
                sectionMapping[sectionName].size += it->sectionHdr.sh_addralign - (sectionMapping[sectionName].size % it->sectionHdr.sh_addralign);
            }
            // Offset of the input section is current size
            it->inSectOffset = sectionMapping[sectionName].size;
            // Either give them all a weak ptr to SectionInfo or iterate and store
            it->outSectIndex = index;
            it->outSectName = sectionName;

            sectionMapping[sectionName].size += it->sectionHdr.sh_size;

            // Update alignment of the output section
            if (it->sectionHdr.sh_addralign > sectionMapping[sectionName].align) {
                sectionMapping[sectionName].align = it->sectionHdr.sh_addralign;
            }
        }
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
    if (segment.phdr.p_align != 0 && offset % segment.phdr.p_align) {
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
        // Empty sections are ignored for adressing
        if (outputShdrs[it].sh_size == 0) {
            continue;
        }
        // Check if offset aligned
        if (outputShdrs[it].sh_addralign != 0 && offset % outputShdrs[it].sh_addralign != 0) {
            // If not, increase both vaddr and offset
            auto incr{outputShdrs[it].sh_addralign - (offset % outputShdrs[it].sh_addralign)};
            offset += incr;
        }

        outputShdrs[it].sh_offset = offset;
        // NOBITS do not occupy space in file
        if (outputShdrs[it].sh_type != SHT_NOBITS) {
            offset += outputShdrs[it].sh_size;
        }
    }
}
//---------------------------------------------------------------------------
void SectionTable::assignSectionsLoad(Elf64_Addr& vaddr, const std::vector<std::string>& sections, Elf64_Addr& offset)
// Assigns addresses and offsets to a vector of sections
{
    for (auto& it : sections) {
        // Empty sections are ignored for adressing
        if (outputShdrs[it].sh_size == 0) {
            continue;
        }
        // Check if vaddr == 0 mod align
        if (outputShdrs[it].sh_addralign != 0 && vaddr % outputShdrs[it].sh_addralign != 0) {
            vaddr += outputShdrs[it].sh_addralign - (vaddr % outputShdrs[it].sh_addralign);
        }
        //TODO do we need alignment between vaddr and offset?
        // Check if offset == 0 mod align
        if (outputShdrs[it].sh_addralign != 0 && offset % outputShdrs[it].sh_addralign != 0) {
            offset += outputShdrs[it].sh_addralign - (offset % outputShdrs[it].sh_addralign);
        }

        // Assign vaddr and offset
        outputShdrs[it].sh_addr = vaddr;
        outputShdrs[it].sh_offset = offset;
        // TLS & NOBITS does not occupy virtual memory
        if (!(outputShdrs[it].sh_type == SHT_NOBITS && (outputShdrs[it].sh_flags & SHF_TLS) != 0)) {
            vaddr += outputShdrs[it].sh_size;
        }
        // NOBITS do not occupy space in file
        if (outputShdrs[it].sh_type != SHT_NOBITS) {
            offset += outputShdrs[it].sh_size;
        }
    }
}
//---------------------------------------------------------------------------
bool SectionTable::sortInputSection(std::shared_ptr<InputSection>& section, std::string_view sectionName)
// Adds the section, returns false in case of incompatible or invalid flags
{
    if (checkFlags(section->sectionHdr.sh_flags)) {
        std::vector<std::string_view> prefixes{
            ".data.rel.ro", ".bss.rel.ro", ".init_array", ".fini_array", ".lrodata",
            ".rodata", ".ldata", ".tdata", ".text", ".lbss", ".tbss", ".data", ".bss"};
        for (auto& prefix : prefixes) {
            if (sectionName.starts_with(prefix)) {
                auto name = std::string{prefix};
                return addInputSection(section, name);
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
void SectionTable::addOutputShdr(std::string& name, std::vector<unsigned char>& shstrtab)
// Adds a single output Shdr taking necessary info from the corresponding input section
{
    // Determine size and alignment
    iterateInputSections(name, outputShdrs.size());

    outputShdrs[name] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), sectionMapping[name].type,
                                   sectionMapping[name].flags, 0, 0, sectionMapping[name].size, 0, 0, sectionMapping[name].align, 0};
    for (auto& ch : name) {
        shstrtab.push_back(ch);
    }
    shstrtab.push_back('\0');
}
//---------------------------------------------------------------------------
void SectionTable::generatePhdrs()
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
    if (!(dataSections.empty() && tlsSections.empty() && globOffTable.gotIndex.empty())) {
        // GOT section needs separate writing and is thus handled independently
        std::vector<std::string> tlsdata = tlsSections;
        tlsdata.insert(tlsdata.end(), dataSections.begin(), dataSections.end());
        /*for (auto& it : tlsdata) {
            std::cout << "tlsdata " << it << std::endl;
        }*/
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
}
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
    if (!globOffTable.gotIndex.empty()) {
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
}
//TODO it seems NOBITS get addr from next not prev, determine if difference
//---------------------------------------------------------------------------
void SectionTable::writeOutputSection(FDWrapper& outFile, std::string& name)
// Writes a single output section to the file
{
    Elf64_Shdr& shdr{outputShdrs[name]};
    // If NOBITS, do not write
    if (shdr.sh_type == SHT_NOBITS) {
        return;
    }
    // Set offset according to shdr
    lseek(outFile.fd, shdr.sh_offset, SEEK_SET);

    if ((sectionMapping[name].flags & SHF_MERGE) != 0) {
        //TODO iterate over insects
        //TODO write the stored items
        //TODO deal with relocations via records of location change
    } else {
        // Iterate over input sections
        for (auto& inSect : sectionMapping[name].inSects) {
            if (globOffTable.gotIndex.empty()) {
                inSect->writeAndRelocate(shdr.sh_addr, outFile, shdr.sh_offset, globOffTable, 0);
            } else {
                inSect->writeAndRelocate(shdr.sh_addr, outFile, shdr.sh_offset, globOffTable, outputShdrs[".got"].sh_offset);
            }
        }
    }
}
//---------------------------------------------------------------------------
} // namespace cppld
