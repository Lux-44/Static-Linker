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
void concatVectorString(std::vector<unsigned char>& vec, std::string& str)
// Concatenates string chars + terminating null byte onto vector of unsigned chars
{
    for (auto& ch : str) {
        vec.push_back(ch);
    }
    vec.push_back('\0');
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
bool SectionTable::addInputSection(std::shared_ptr<InputSection>& section, std::string& sectionName)
// Adds the section, returns false on incompatible flags
{
    // Group is ignored and thus stripped away
    section->sectionHdr.sh_flags &= ~SHF_GROUP;
    // Create new SectionInfo
    if (!sectionMapping.contains(sectionName)) {
        // Check if entry size 1 in case of string
        if ((section->sectionHdr.sh_flags & SHF_MERGE) != 0 && (section->sectionHdr.sh_flags & SHF_STRINGS) != 0 && section->sectionHdr.sh_entsize != 1) {
            std::cerr << "WARNING: merging of string sections with character size " << section->sectionHdr.sh_entsize << " is not supported" << sectionName << std::endl;
            section->sectionHdr.sh_flags &= ~SHF_MERGE;
        }
        sectionMapping[sectionName] = std::make_shared<OutputSection>(section->sectionHdr.sh_flags, section->sectionHdr.sh_type, sectionName);
        sectionMapping[sectionName]->inSects.push_back(section);
        sectionMapping[sectionName]->entsize = sectionMapping[sectionName]->inSects[0]->sectionHdr.sh_entsize;

    } else if ((section->sectionHdr.sh_flags | SHF_MERGE | SHF_STRINGS) == (sectionMapping[sectionName]->flags | SHF_MERGE | SHF_STRINGS)) {
        // Flags have to match, ignoring differences w.r.t. SHF_MERGE and SHF_STRINGS for now
        // Check if entry size 1 in case of string
        if ((section->sectionHdr.sh_flags & SHF_MERGE) != 0 && (section->sectionHdr.sh_flags & SHF_STRINGS) != 0 && section->sectionHdr.sh_entsize != 1) {
            std::cerr << "WARNING: merging of string sections with character size " << section->sectionHdr.sh_entsize << " is not supported" << sectionName << std::endl;
            section->sectionHdr.sh_flags &= ~SHF_MERGE;
        }
        sectionMapping[sectionName]->inSects.push_back(section);
        sectionMapping[sectionName]->flags &= section->sectionHdr.sh_flags;

    } else {
        // Incompatible flags
        std::cerr << "ERROR: incompatible flags " << std::hex << section->sectionHdr.sh_flags << " and " << sectionMapping[sectionName]->flags << " in section " << sectionName << std::endl;
        return false;
    }
    sectionMapping[sectionName]->processInSectBack();
    section->outSectPtr = sectionMapping[sectionName]->shared_from_this();
    return true;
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
    }

    segment.phdr.p_offset = offset;
    segment.phdr.p_vaddr = vaddr;
    segment.phdr.p_paddr = vaddr;

    assignSectionsLoad(vaddr, segment.nameIndex, segment.nameCount, offset);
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
void SectionTable::assignSectionsNoLoad(size_t nameIndex, size_t nameCount, Elf64_Addr& offset)
// Assigns offsets to a vector of sections
{
    for (size_t i{0}; i < nameCount; ++i) {
        auto& it{outSectNames[nameIndex + i]};
        // for (auto& it : sections) {
        assert(outputShdrs.contains(it));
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
void SectionTable::assignSectionsLoad(Elf64_Addr& vaddr, size_t nameIndex, size_t nameCount, Elf64_Addr& offset)
// Assigns addresses and offsets to a vector of sections
{
    for (size_t i{0}; i < nameCount; ++i) {
        auto& it{outSectNames[nameIndex + i]};
        // for (auto& it : sections) {
        assert(outputShdrs.contains(it));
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

        auto vaddrMod{vaddr % pageSize};
        auto offMod{offset % pageSize};
        if (vaddrMod != offMod) {
            if (vaddrMod > offMod) {
                offset += vaddrMod - offMod;
            } else {
                // Go to next page and then add
                offset += (pageSize - offMod) + vaddrMod;
            }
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
    std::vector<std::string> rOnlySections;
    /// RE text segment
    std::vector<std::string> textSections;
    /// R segment of sections with SHF_TLS (.tdata belongs in data segment)
    std::vector<std::string> tlsSections;
    /// RW data segment (hypothetically RWX would also end up in here)
    std::vector<std::string> dataSections;
    /// sections without alloc flag, excluding symtab, strtab, shstrtab
    std::vector<std::string> noAllocSections;

    for (auto& it : sectionMapping) {
        if ((it.second->flags & SHF_TLS) != 0) {
            // Push NOBITS to the back, everything else to the front
            if (it.second->type == SHT_NOBITS) {
                tlsSections.emplace_back(it.first);
            } else {
                tlsSections.emplace(tlsSections.begin(), it.first);
            }
        } else if ((it.second->flags & SHF_ALLOC) != 0) {
            if ((it.second->flags & SHF_WRITE) != 0) {
                if (it.second->type == SHT_NOBITS) {
                    dataSections.emplace_back(it.first);
                } else {
                    dataSections.emplace(dataSections.begin(), it.first);
                }
            } else if ((it.second->flags & SHF_EXECINSTR) != 0) {
                if (it.second->type == SHT_NOBITS) {
                    textSections.emplace_back(it.first);
                } else {
                    textSections.emplace(textSections.begin(), it.first);
                }
            } else {
                rOnlySections.push_back(it.first);
            }
        } else {
            noAllocSections.push_back(it.first);
        }
    }
    rOnlySegment = NameSegment{0, rOnlySections.size()};
    outSectNames.insert(outSectNames.end(), rOnlySections.begin(), rOnlySections.end());
    textSegment = NameSegment{outSectNames.size(), textSections.size()};
    outSectNames.insert(outSectNames.end(), textSections.begin(), textSections.end());
    tlsSegment = NameSegment{outSectNames.size(), tlsSections.size()};
    outSectNames.insert(outSectNames.end(), tlsSections.begin(), tlsSections.end());
    if (!globOffTable.gotRelIndex.empty()) {
        gotSegment = NameSegment{outSectNames.size(), 1};
        outSectNames.emplace_back(gotSectName);
    }
    dataSegment = NameSegment{outSectNames.size(), dataSections.size()};
    outSectNames.insert(outSectNames.end(), dataSections.begin(), dataSections.end());
    noAllocSegment = NameSegment{outSectNames.size(), noAllocSections.size()};
    outSectNames.insert(outSectNames.end(), noAllocSections.begin(), noAllocSections.end());
    synthSegment = NameSegment{outSectNames.size(), 3};
    outSectNames.emplace_back(symtabName);
    outSectNames.emplace_back(strtabName);
    outSectNames.emplace_back(shstrtabName);
}
//---------------------------------------------------------------------------
void SectionTable::addOutputShdr(std::string& name, std::vector<unsigned char>& shstrtab)
// Adds a single output Shdr taking necessary info from the corresponding input section
{
    // Assign the output section its final index
    sectionMapping[name]->outSectIndex = outputShdrs.size();
    outputShdrs[name] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), sectionMapping[name]->type,
                                   sectionMapping[name]->flags, 0, 0, sectionMapping[name]->size, 0, 0, sectionMapping[name]->align, sectionMapping[name]->entsize};
    concatVectorString(shstrtab, name);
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
    /*if (!rOnlySections.empty()) {
        pHdrs[2] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R, 0, 0, 0, 0, 0, pageSize}, rOnlySections};
        ++phdrNum;
    }*/
    if (rOnlySegment.size != 0) {
        //       std::cout << "ronly " << rndex << " " << ronlySize << std::endl;
        pHdrs[2] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R, 0, 0, 0, 0, 0, pageSize}, rOnlySegment.index, rOnlySegment.size};
        ++phdrNum;
    }
    // RE LOAD segment, text
    /*if (!textSections.empty()) {
        pHdrs[3] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R | PF_X, 0, 0, 0, 0, 0, pageSize}, textSections};
        ++phdrNum;
    }*/
    if (textSegment.size != 0) {
        //   std::cout << "text " << textIndex << " " << textSize << std::endl;
        pHdrs[3] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R | PF_X, 0, 0, 0, 0, 0, pageSize}, textSegment.index, textSegment.size};
        ++phdrNum;
    }
    // RW LOAD segment, data, includes tls and .got
    /*if (!(dataSections.empty() && tlsSections.empty() && globOffTable.gotRelIndex.empty())) {
        // GOT section needs separate writing and is thus handled independently
        std::vector<std::string> tlsdata = tlsSections;
        tlsdata.insert(tlsdata.end(), dataSections.begin(), dataSections.end());

        pHdrs[4] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R | PF_W, 0, 0, 0, 0, 0, pageSize}, tlsdata};
        ++phdrNum;
    }*/
    if (!(dataSegment.size == 0 && tlsSegment.size == 0 && gotSegment.size == 0)) {
        // GOT section needs separate writing and is thus handled independently
        size_t index;

        if (tlsSegment.size != 0) {
            index = tlsSegment.index;
        } else if (gotSegment.size != 0) {
            index = gotSegment.index;
        } else {
            index = dataSegment.index;
        }
        std::cout << "tlsgotdata " << index << " " << tlsSegment.size + gotSegment.size + dataSegment.size << std::endl;

        pHdrs[4] = OutputSegment{Elf64_Phdr{PT_LOAD, PF_R | PF_W, 0, 0, 0, 0, 0, pageSize}, index, tlsSegment.size + gotSegment.size + dataSegment.size};
        ++phdrNum;
    }
    // R TLS segment
    /*if (!tlsSections.empty()) {
        pHdrs[5] = OutputSegment{Elf64_Phdr{PT_TLS, PF_R, 0, 0, 0, 0, 0, 0}, tlsSections};
        ++phdrNum;
    }*/
    if (tlsSegment.size != 0) {
        std::cout << "tls " << tlsSegment.index << " " << tlsSegment.size << std::endl;
        pHdrs[5] = OutputSegment{Elf64_Phdr{PT_TLS, PF_R, 0, 0, 0, 0, 0, 0}, tlsSegment.index, tlsSegment.size};
        ++phdrNum;
    }
    // RW GNU_STACK segment (offset, vaddr, paddr, filesize, memsize  = 0) (always needed)
    pHdrs[6] = OutputSegment{Elf64_Phdr{PT_GNU_STACK, PF_R | PF_W, 0, 0, 0, 0, 0, 0x10}};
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

    // First R LOAD needs to cover ehdr and phdrs, correct segment sizes, offset, and vaddr manually
    pHdrs[1].phdr.p_offset = 0;
    pHdrs[1].phdr.p_vaddr = initVaddr;
    pHdrs[1].phdr.p_paddr = initVaddr;
    pHdrs[1].phdr.p_filesz = sizeof(Elf64_Ehdr) + phdrNum * sizeof(Elf64_Phdr);
    pHdrs[1].phdr.p_memsz = sizeof(Elf64_Ehdr) + phdrNum * sizeof(Elf64_Phdr);

    // Before first section of first normal LOAD segment increase offset and vaddr
    vaddr += sizeof(Elf64_Ehdr) + sizeof(Elf64_Phdr) * phdrNum;
    offset += sizeof(Elf64_Ehdr) + sizeof(Elf64_Phdr) * phdrNum;

    // Check if there is a .got section to process
    /*if (!globOffTable.gotRelIndex.empty()) {
        pHdrs[4].sections.emplace(pHdrs[4].sections.begin() + tlsSections.size(), gotSectName);
    }*/
    /*for (auto& it : pHdrs[4].sections) {
        std::cout << it << std::endl;
    }*/

    // The R, RE, and RW segments may be empty but otherwise get processed normally
    for (size_t i{2}; i < 5; ++i) {
        if (pHdrs[i].phdr.p_type == PT_LOAD) {
            assignLoadSegment(vaddr, pHdrs[i], offset);
        }
    }

    // If a TLS segment exists, it receives the same vaddr and offset as the RW segment where the TLS sections are placed
    if (pHdrs[5].phdr.p_type == PT_TLS) {
        std::cout << "generating TLS" << std::endl;
        pHdrs[5].phdr.p_offset = pHdrs[4].phdr.p_offset;
        pHdrs[5].phdr.p_vaddr = pHdrs[4].phdr.p_vaddr;
        pHdrs[5].phdr.p_paddr = pHdrs[4].phdr.p_paddr;

        // If TLS only contains NOBITS
        /*if (outputShdrs[tlsSections[0]].sh_type == SHT_NOBITS) {
            pHdrs[5].phdr.p_filesz = outputShdrs[tlsSections[0]].sh_offset - pHdrs[5].phdr.p_offset;
        }*/
        if (outputShdrs[outSectNames[tlsSegment.index]].sh_type == SHT_NOBITS) {
            pHdrs[5].phdr.p_filesz = outputShdrs[outSectNames[tlsSegment.index]].sh_offset - pHdrs[5].phdr.p_offset;
        }
        /*for (size_t i{0}; i < tlsSections.size(); ++i) {
            // Get align for tls segment
            if (outputShdrs[tlsSections[i]].sh_addralign > pHdrs[5].phdr.p_align) {
                pHdrs[5].phdr.p_align = outputShdrs[tlsSections[i]].sh_addralign;
            }
            // Find last non-NOBITS section if it exists to set file size
            if ((outputShdrs[tlsSections[i]].sh_type != SHT_NOBITS && i == tlsSections.size() - 1) || (outputShdrs[tlsSections[i]].sh_type != SHT_NOBITS && outputShdrs[tlsSections[i + 1]].sh_type == SHT_NOBITS)) {
                pHdrs[5].phdr.p_filesz = outputShdrs[tlsSections[i]].sh_offset + outputShdrs[tlsSections[i]].sh_size - pHdrs[5].phdr.p_offset;
            }
        }*/
        for (size_t i{0}; i < tlsSegment.size; ++i) {
            // Get align for tls segment
            if (outputShdrs[outSectNames[tlsSegment.index + i]].sh_addralign > pHdrs[5].phdr.p_align) {
                pHdrs[5].phdr.p_align = outputShdrs[outSectNames[tlsSegment.index + i]].sh_addralign;
            }
            // Find last non-NOBITS section if it exists to set file size
            if ((outputShdrs[outSectNames[tlsSegment.index + i]].sh_type != SHT_NOBITS && i == tlsSegment.size - 1) || (outputShdrs[outSectNames[tlsSegment.index + i]].sh_type != SHT_NOBITS && outputShdrs[outSectNames[tlsSegment.index + i + 1]].sh_type == SHT_NOBITS)) {
                pHdrs[5].phdr.p_filesz = outputShdrs[outSectNames[tlsSegment.index + i]].sh_offset + outputShdrs[outSectNames[tlsSegment.index + i]].sh_size - pHdrs[5].phdr.p_offset;
            }
        }

        pHdrs[5].phdr.p_memsz = outputShdrs[outSectNames[tlsSegment.index + tlsSegment.size - 1]].sh_addr + outputShdrs[outSectNames[tlsSegment.index + tlsSegment.size - 1]].sh_size - pHdrs[5].phdr.p_vaddr;
    }
    // Process the sections not covered by any segment
    assignSectionsNoLoad(noAllocSegment.index, noAllocSegment.size, offset);
    //assignSectionsNoLoad(noAllocSections, offset);
    // Process symtab and strtabs
    assignSectionsNoLoad(synthSegment.index, synthSegment.size, offset);
    // assignSectionsNoLoad(std::vector<std::string>{symtabName, strtabName, shstrtabName}, offset);
}
//---------------------------------------------------------------------------
void SectionTable::writeOutputSection(FDWrapper& outFile, std::vector<std::thread>& threadPool, std::string& name)
// Writes a single output section to the file
{
    Elf64_Addr gotAddr{0};
    if (!globOffTable.gotRelIndex.empty()) {
        gotAddr = outputShdrs[gotSectName].sh_addr;
    }
    auto& got{globOffTable};
    // got is written last
    if (name != gotSectName) {
        Elf64_Shdr& shdr{outputShdrs[name]};
        // If NOBITS, do not write
        if (shdr.sh_type != SHT_NOBITS) {
            for (auto& inSect : sectionMapping[name]->inSects) {
                threadPool.emplace_back([&inSect, &outFile, &shdr, &got, gotAddr] {
                    inSect->writeAndRelocate(shdr.sh_addr, outFile, shdr.sh_offset, got, gotAddr);
                });
                // inSect->writeAndRelocate(shdr.sh_addr, outFile, shdr.sh_offset, globOffTable, gotAddr);
            }
        }
    } else {
        std::cout << "ALARM writing got like norml" << std::endl;
    }
}
//---------------------------------------------------------------------------
void SectionTable::writeShdrs(FDWrapper& outFile)
// Writes the shdrs to the file
{
    assert(outputShdrs.contains(""));
    write(outFile.fd, &outputShdrs[""], sizeof(Elf64_Shdr));
    for (auto& name : outSectNames) {
        write(outFile.fd, &outputShdrs[name], sizeof(Elf64_Shdr));
    }
}
//---------------------------------------------------------------------------
} // namespace cppld
