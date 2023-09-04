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
void MergeSectionInfo::iterateInputSections(std::string& sectionName, size_t index) {
    (void) sectionName;
    (void) index;
    for (auto& it : inSects) {
        // Get temp memory for it
        TempMemory<char> inMem{it->sectionHdr.sh_size};
        if (it->module.expired()) {
            //TODO error
        }
        inMem.copyInto(it->module.lock()->getRawAccess() + it->sectionHdr.sh_offset, it->sectionHdr.sh_size);
        if ((flags & SHF_STRINGS) != 0) {
            //TODO if strings, iterate through temp memory at step between null bytes

        } else {
            //TODO if not strings, iterate through temp memory at step of entsize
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
} // namespace cppld
//---------------------------------------------------------------------------
