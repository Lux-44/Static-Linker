#include "lib/SectionInfo.hpp"
#include "lib/Module.hpp"
#include "lib/TempMemory.hpp"
#include <cassert>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
bool SectionInfo::mergeSections(size_t destIndex, size_t srcIndex)
// Merges input section at srcIndex into section at destIndex
{
    assert(destIndex != srcIndex);
    std::cout << "would like to merge " << srcIndex << " into " << destIndex << std::endl;
    // Access memory of both
    const char* destMem;
    Elf64_Xword destSize;
    if (auto destPtr = inSects[destIndex]->module.lock()) {
        destMem = destPtr->getRawAccess() + inSects[destIndex]->sectionHdr.sh_offset;
        destSize = inSects[destIndex]->sectionHdr.sh_size;
    } else {
        std::cerr << "ERROR: unable to access memory when merging sections" << std::endl;
        return false;
    }

    const char* srcMem;
    Elf64_Xword srcSize;
    if (auto srcPtr = inSects[srcIndex]->module.lock()) {
        srcMem = srcPtr->getRawAccess() + inSects[srcIndex]->sectionHdr.sh_offset;
        srcSize = inSects[srcIndex]->sectionHdr.sh_size;
    } else {
        std::cerr << "ERROR: unable to access memory when merging sections" << std::endl;
        return false;
    }
    if ((inSects[destIndex]->sectionHdr.sh_flags & SHF_STRINGS) != 0) {
        // TODO  strings in nullbyte steps
    } else {
        // The number of successfully merged elements
        size_t succMerges{0};
        // Extract elements from src memory, compare each against all from dest memory
        Elf64_Xword entSize{inSects[destIndex]->sectionHdr.sh_entsize};
        for (size_t srcIt{0}; srcIt < (srcSize / entSize); srcIt += entSize) {
            for (size_t destIt{0}; destIt < (destSize / entSize); destIt += entSize) {
                if (std::memcmp(destMem + destIt, srcMem + srcIt, entSize) == 0) {
                    // Elements are the same
                    // Record change to location in dest
                    ++succMerges;
                    inSects[srcIndex]->mergeRecords.emplace(srcIt, inSects[destIndex]->inSectOffset + destIt);
                } else {
                    // Record change to new location in src
                    ///TODO bad idea, to map to insect offset too, since accessing in memory that only has this input section
                    // New offset is old one minus number of successfully merged elements * entsize
                    inSects[srcIndex]->mergeRecords.emplace(srcIt, inSects[srcIndex]->inSectOffset + srcIt - (succMerges * entSize));
                    // Copy element into the merged elements
                    for (size_t elemIt{srcIt}; elemIt < srcIt + entSize; ++elemIt) {
                        inSects[srcIndex]->mergedElements.push_back(srcMem[elemIt]);
                    }
                }
            }
        }
    }
    return true;
}
//---------------------------------------------------------------------------
void SectionInfo::iterateInputSections(std::string& sectionName, size_t index)
// Assigns offset within output section to input sections
{
    for (size_t i{0}; i < inSects.size(); ++i) {
        auto& inSect{*(inSects[i])};

        //TODO merging
        // Check if the input section may be merged into previous input sections
        if ((inSect.sectionHdr.sh_flags & SHF_MERGE) != 0) {
            std::cout << "have merge section " << i << std::endl;

            // Check if there has already been a merge input section with same flags and entsize
            if (mergeOptions.contains(inSect.sectionHdr.sh_flags)) {
                auto range{mergeOptions.equal_range(inSect.sectionHdr.sh_flags)};
                // Check all options with same flags
                for (auto it{range.first}; it != range.second; ++it) {
                    // Merging can only occur if entry sizes match
                    if (inSects[it->second]->sectionHdr.sh_entsize == inSect.sectionHdr.sh_entsize) {
                        // TODO yay, can merge into
                        mergeSections(it->second, i);
                        break;
                    }
                }
                // TODO do not emplace after merging
                // If no options match, record as future option
                mergeOptions.emplace(inSect.sectionHdr.sh_flags, i);
            } else {
                // Record as future merge option
                mergeOptions.emplace(inSect.sectionHdr.sh_flags, i);
            }
        }

        // Check if padding before input section necessary
        if (inSect.sectionHdr.sh_addralign != 0 && (size % inSect.sectionHdr.sh_addralign) != 0) {
            size += inSect.sectionHdr.sh_addralign - (size % inSect.sectionHdr.sh_addralign);
        }
        // Offset of the input section is current size of the section
        inSect.inSectOffset = size;
        inSect.outSectIndex = index;
        inSect.outSectName = sectionName;

        size += inSect.sectionHdr.sh_size;

        // Update alignment of the output section
        if (inSect.sectionHdr.sh_addralign > align) {
            align = inSect.sectionHdr.sh_addralign;
        }
    }
}
//---------------------------------------------------------------------------
bool SectionInfo::writeOutput(FDWrapper& outFile, Elf64_Shdr& outShdr, GlobalOffsetTable& globOffTable, Elf64_Off gotOffset)
// Writes a single output section to the file
{
    // Set offset according to shdr
    lseek(outFile.fd, static_cast<long>(outShdr.sh_offset), SEEK_SET);
    // Iterate over input sections
    for (auto& inSect : inSects) {
        assert(inSect->module.lock());
        if (!inSect->writeAndRelocate(outShdr.sh_addr, outFile, outShdr.sh_offset, globOffTable, gotOffset)) {
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
