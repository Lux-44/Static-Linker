#include "lib/OutputSection.hpp"
#include "lib/Module.hpp"
#include "lib/TempMemory.hpp"
#include <cassert>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace { // Helper functions
//---------------------------------------------------------------------------
size_t getStringLength(const char* section, size_t index, size_t sectionLen)
/// Returns the length of a null-terminated string (including null terminal) within a SHF_STRINGS section
{
    size_t length{0};
    while ((index + length) < sectionLen) {
        ++length;
        if (section[index + length] == 0) {
            return length;
        }
    }
    // Return 0 if there is no properly terminated string at the index
    return 0;
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
bool OutputSection::mergeStringSections(size_t destIndex, size_t srcIndex)
// Merges input section at srcIndex into section at destIndex (SHF_STRINGS)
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
    // Iterate over all strings in the src
    size_t srcIt{0};
    while (srcIt < srcSize) {
        size_t srcStrLen{getStringLength(srcMem, srcIt, srcSize)};
        if (srcStrLen == 0) {
            // TODO figure out what
            break;
        }
        // Iterate over all strings in the dest
        bool merged{false};
        size_t destIt{0};
        while (destIt < destSize) {
            size_t destStrLen{getStringLength(destMem, destIt, destSize)};
            if (destStrLen == 0) {
                // TODO figure out what
                break;
            }
            if (srcStrLen == destStrLen && std::memcmp(destMem + destIt, srcMem + srcIt, destStrLen) == 0) {
                // Record change to location in dest
                inSects[srcIndex]->mergeRecords.emplace(srcIt, inSects[destIndex]->inSectOffset + destIt);
                merged = true;
                break;
            }
            destIt += destStrLen;
        }
        if (!merged) {
            // No merge of this src element possible, record change to new location in src
            inSects[srcIndex]->mergeRecords.emplace(srcIt, inSects[srcIndex]->inSectOffset + inSects[srcIndex]->remainingElements.size());
            // Append element to the merged elements
            for (size_t elemIt{srcIt}; elemIt < srcIt + srcStrLen; ++elemIt) {
                inSects[srcIndex]->remainingElements.push_back(srcMem[elemIt]);
            }
        }
        srcIt += srcStrLen;
    }
    return true;
}
//---------------------------------------------------------------------------
bool OutputSection::mergeSections(size_t destIndex, size_t srcIndex)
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
    // Extract all elements from src memory, compare each against all from dest memory
    Elf64_Xword entSize{inSects[destIndex]->sectionHdr.sh_entsize};
    for (size_t srcIt{0}; srcIt < srcSize; srcIt += entSize) {
        bool merged{false};
        for (size_t destIt{0}; destIt < destSize; destIt += entSize) {
            if (std::memcmp(destMem + destIt, srcMem + srcIt, entSize) == 0) {
                // Record change to location in dest
                inSects[srcIndex]->mergeRecords.emplace(srcIt, inSects[destIndex]->inSectOffset + destIt);
                merged = true;
                break;
            }
        }
        if (!merged) {
            // No merge of this src element possible, record change to new location in src
            inSects[srcIndex]->mergeRecords.emplace(srcIt, inSects[srcIndex]->inSectOffset + inSects[srcIndex]->remainingElements.size());
            // Append element to the merged elements
            for (size_t elemIt{srcIt}; elemIt < srcIt + entSize; ++elemIt) {
                inSects[srcIndex]->remainingElements.push_back(srcMem[elemIt]);
            }
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool OutputSection::processInSect(size_t i, size_t index) {
    auto& inSect{*(inSects[i])};
    // Check if padding before input section necessary
    if (inSect.sectionHdr.sh_addralign != 0 && (size % inSect.sectionHdr.sh_addralign) != 0) {
        size += inSect.sectionHdr.sh_addralign - (size % inSect.sectionHdr.sh_addralign);
    }
    // Update alignment of the output section
    if (inSect.sectionHdr.sh_addralign > align) {
        align = inSect.sectionHdr.sh_addralign;
    }
    // Offset of the input section is current size of the óutput section
    inSect.inSectOffset = size;
    inSect.outSectIndex = index;
    if (inSect.sectionHdr.sh_entsize != entsize) {
        entsize = 0;
    }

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
                    // Attempt to merge
                    if ((inSects[i]->sectionHdr.sh_flags & SHF_STRINGS) != 0) {
                        if (!mergeStringSections(it->second, i)) {
                            return false;
                        }
                    } else {
                        if (!mergeSections(it->second, i)) {
                            return false;
                        }
                    }
                    // Irrespective of anything got actually merged, the size of the input section is now the size of elements still in this section
                    size += inSects[i]->remainingElements.size();
                    return true;
                }
            }
            // If no options match, record as future option
            mergeOptions.emplace(inSect.sectionHdr.sh_flags, i);
        } else {
            // Record as future merge option
            mergeOptions.emplace(inSect.sectionHdr.sh_flags, i);
        }
    }
    size += inSect.sectionHdr.sh_size;
    return true;
}
//---------------------------------------------------------------------------
bool OutputSection::iterateInputSections(size_t index)
// Assigns offset within output section to input sections
{
    assert(!inSects.empty() && "ERROR: attempting to generate output section without corresponding input sections");
    entsize = inSects[0]->sectionHdr.sh_entsize;
    for (size_t i{0}; i < inSects.size(); ++i) {
        if (!processInSect(i, index)) {
            return false;
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool OutputSection::writeOutput(FDWrapper& outFile, Elf64_Shdr& outShdr, GlobalOffsetTable& globOffTable, Elf64_Off gotOffset)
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
