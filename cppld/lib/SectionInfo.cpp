#include "lib/SectionInfo.hpp"
#include "lib/Module.hpp"
#include "lib/TempMemory.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
void SectionInfo::iterateInputSections(std::string& sectionName, size_t index)
// Assigns offset within output section to input sections
{
    for (auto& it : inSects) {
        // Check if padding before input section necessary
        if (it->sectionHdr.sh_addralign != 0 && (size % it->sectionHdr.sh_addralign) != 0) {
            size += it->sectionHdr.sh_addralign - (size % it->sectionHdr.sh_addralign);
        }
        // Offset of the input section is current size
        it->inSectOffset = size;
        it->outSectIndex = index;
        it->outSectName = sectionName;

        size += it->sectionHdr.sh_size;

        // Update alignment of the output section
        if (it->sectionHdr.sh_addralign > align) {
            align = it->sectionHdr.sh_addralign;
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
/*void MergeSectionInfo::iterateInputSections(std::string& sectionName, size_t index) {
    (void) sectionName;
    (void) index;
    for (auto& it : inSects) {
        // Get temp memory for it
        TempMemory<char> inputMem{it->sectionHdr.sh_size};
        if (it->module.expired()) {
            //TODO error
        }
        inputMem.copyInto(it->module.lock()->getRawAccess() + it->sectionHdr.sh_offset, it->sectionHdr.sh_size);
        if ((flags & SHF_STRINGS) != 0) {
            //TODO if strings, iterate through temp memory at step between null bytes

        } else {
            //TODO if not strings, iterate through temp memory at step of entsize
            for (size_t i{0}; i < it->sectionHdr.sh_size; i += entsize) {
                if (inputMem[i]) {
                }
            }
        }
        //TODO Compare items against stored items
        //TODO leave some record as indication of new location
        //TODO in sect offset not needed
        //TODO in sect padding might be needed
        //TODO size is size of stored items in the end
        //TODO align is updated normally
    }
}
//---------------------------------------------------------------------------
bool MergeSectionInfo::writeOutput(FDWrapper& outFile, Elf64_Shdr& outShdr, GlobalOffsetTable& globOffTable, Elf64_Off gotOffset)
// Writes a single output section to the file
{
    (void) outFile;
    (void) outShdr;
    (void) globOffTable;
    (void) gotOffset;
    //TODO iterate over insects
    //TODO write the stored items
    //TODO deal with relocations via records of location change
    return true;
}*/
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
