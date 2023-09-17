#include "lib/OutputSection.hpp"
#include "lib/Module.hpp"
#include "lib/TempMemory.hpp"
#include <cassert>
#include <iostream>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace { // Helper functions
//---------------------------------------------------------------------------
size_t getStringLength(const char* section, size_t index, size_t sectionLen)
/// Returns the length of a null-terminated string (including null terminal) within a SHF_STRINGS section
{
    for (size_t length{0}; (index + length) < sectionLen; ++length) {
        if (section[index + length] == 0) {
            return length + 1;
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
    // Access memory of both
    const char* destMem;
    Elf64_Xword destSize;
    if (auto destPtr = inSects[destIndex]->modulePtr.lock()) {
        assert(inSects[destIndex]->sectionHdr.sh_offset + inSects[destIndex]->sectionHdr.sh_size <= destPtr->getSize() && "ERROR: attempting to access mapped memory with invalid file size and offset");
        destMem = destPtr->getRawAccess() + inSects[destIndex]->sectionHdr.sh_offset;
        destSize = inSects[destIndex]->sectionHdr.sh_size;
    } else {
        std::cerr << "ERROR: unable to access memory when merging " << outSectName << std::endl;
        return false;
    }

    const char* srcMem;
    Elf64_Xword srcSize;
    if (auto srcPtr = inSects[srcIndex]->modulePtr.lock()) {
        assert(inSects[srcIndex]->sectionHdr.sh_offset + inSects[srcIndex]->sectionHdr.sh_size <= srcPtr->getSize() && "ERROR: attempting to access mapped memory with invalid file size and offset");
        srcMem = srcPtr->getRawAccess() + inSects[srcIndex]->sectionHdr.sh_offset;
        srcSize = inSects[srcIndex]->sectionHdr.sh_size;
    } else {
        std::cerr << "ERROR: unable to access memory when merging " << outSectName << std::endl;
        return false;
    }
    // Iterate over all strings in the src
    size_t srcIt{0};
    while (srcIt < srcSize) {
        size_t srcStrLen{getStringLength(srcMem, srcIt, srcSize)};
        if (srcStrLen == 0) {
            break;
        }
        // Iterate over all strings in the dest
        bool merged{false};
        size_t destIt{0};
        while (destIt < destSize) {
            size_t destStrLen{getStringLength(destMem, destIt, destSize)};
            if (destStrLen == 0) {
                break;
            }
            if (srcStrLen == destStrLen && std::memcmp(destMem + destIt, srcMem + srcIt, destStrLen) == 0) {
                // Record change to location in dest
                for (size_t i{0}; i < srcStrLen; ++i) {
                    inSects[srcIndex]->mergeRecords.emplace(srcIt + i, inSects[destIndex]->inSectOffset + destIt + i);
                }

                merged = true;
                break;
            }
            destIt += destStrLen;
        }
        if (!merged) {
            // No merge of this src element possible, record change to new location in src
            for (size_t i{0}; i < srcStrLen; ++i) {
                inSects[srcIndex]->mergeRecords.emplace(srcIt + i, inSects[srcIndex]->inSectOffset + inSects[srcIndex]->remainingElements.size() + i);
            }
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
    // Access memory of both
    const char* destMem;
    Elf64_Xword destSize;
    if (auto destPtr = inSects[destIndex]->modulePtr.lock()) {
        assert(inSects[destIndex]->sectionHdr.sh_offset + inSects[destIndex]->sectionHdr.sh_size <= destPtr->getSize() && "ERROR: attempting to access mapped memory with invalid file size and offset");
        destMem = destPtr->getRawAccess() + inSects[destIndex]->sectionHdr.sh_offset;
        destSize = inSects[destIndex]->sectionHdr.sh_size;
    } else {
        std::cerr << "ERROR: unable to access memory when merging " << outSectName << std::endl;
        return false;
    }

    const char* srcMem;
    Elf64_Xword srcSize;
    if (auto srcPtr = inSects[srcIndex]->modulePtr.lock()) {
        assert(inSects[srcIndex]->sectionHdr.sh_offset + inSects[srcIndex]->sectionHdr.sh_size <= srcPtr->getSize() && "ERROR: attempting to access mapped memory with invalid file size and offset");
        srcMem = srcPtr->getRawAccess() + inSects[srcIndex]->sectionHdr.sh_offset;
        srcSize = inSects[srcIndex]->sectionHdr.sh_size;
    } else {
        std::cerr << "ERROR: unable to access memory when merging " << outSectName << std::endl;
        return false;
    }
    // Extract all elements from src memory, compare each against all from dest memory
    Elf64_Xword entSize{inSects[destIndex]->sectionHdr.sh_entsize};
    for (size_t srcIt{0}; srcIt < srcSize; srcIt += entSize) {
        bool merged{false};
        for (size_t destIt{0}; destIt < destSize; destIt += entSize) {
            if (std::memcmp(destMem + destIt, srcMem + srcIt, entSize) == 0) {
                // Record change to location in dest
                for (size_t i{0}; i < entSize; ++i) {
                    inSects[srcIndex]->mergeRecords.emplace(srcIt + i, inSects[destIndex]->inSectOffset + destIt + i);
                }
                merged = true;
                break;
            }
        }
        if (!merged) {
            // No merge of this src element possible, record change to new location in src
            for (size_t i{0}; i < entSize; ++i) {
                inSects[srcIndex]->mergeRecords.emplace(srcIt + i, inSects[srcIndex]->inSectOffset + inSects[srcIndex]->remainingElements.size() + i);
            }
            // Append element to the merged elements
            for (size_t elemIt{srcIt}; elemIt < srcIt + entSize; ++elemIt) {
                inSects[srcIndex]->remainingElements.push_back(srcMem[elemIt]);
            }
        }
    }
    return true;
}
//---------------------------------------------------------------------------
bool OutputSection::processInSectBack()
// Process the last added input section
{
    assert(!inSects.empty());
    auto& inSect{*(inSects.back())};
    // Check if padding before input section necessary
    if (inSect.sectionHdr.sh_addralign != 0 && (size % inSect.sectionHdr.sh_addralign) != 0) {
        inSect.paddingOffset = size;
        size += inSect.sectionHdr.sh_addralign - (size % inSect.sectionHdr.sh_addralign);
    }
    // Update alignment of the output section
    if (inSect.sectionHdr.sh_addralign > align) {
        align = inSect.sectionHdr.sh_addralign;
    }
    // Offset of the input section is current size of the óutput section
    inSect.inSectOffset = size;
    // inSect.outSectIndex = outSectInd;
    if (inSect.sectionHdr.sh_entsize != entsize) {
        entsize = 0;
    }

    // Check if the input section may be merged into previous input sections
    if ((inSect.sectionHdr.sh_flags & SHF_MERGE) != 0) {
        // Check if there has already been a merge input section with same flags and entsize
        if (mergeOptions.contains(inSect.sectionHdr.sh_flags)) {
            auto range{mergeOptions.equal_range(inSect.sectionHdr.sh_flags)};
            // Check all options with same flags
            for (auto it{range.first}; it != range.second; ++it) {
                // Merging can only occur if entry sizes match
                if (inSects[it->second]->sectionHdr.sh_entsize == inSect.sectionHdr.sh_entsize) {
                    // Attempt to merge
                    if ((inSect.sectionHdr.sh_flags & SHF_STRINGS) != 0) {
                        if (!mergeStringSections(it->second, inSects.size() - 1)) {
                            return false;
                        }
                    } else {
                        if (!mergeSections(it->second, inSects.size() - 1)) {
                            return false;
                        }
                    }
                    // Irrespective of anything got actually merged, the size of the input section is now the size of elements still in this section
                    size += inSect.remainingElements.size();
                    return true;
                }
            }
            // If no options match, record as future option
            mergeOptions.emplace(inSect.sectionHdr.sh_flags, inSects.size() - 1);
        } else {
            // Record as future merge option
            mergeOptions.emplace(inSect.sectionHdr.sh_flags, inSects.size() - 1);
        }
    }
    size += inSect.sectionHdr.sh_size;
    return true;
}
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
