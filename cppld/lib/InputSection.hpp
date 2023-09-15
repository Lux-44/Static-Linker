#ifndef H_lib_InputSection
#define H_lib_InputSection
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/GlobalOffsetTable.hpp"
#include "lib/TempMemory.hpp"
#include <cstdlib>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Forward declarations
class Module;
class OutputSection;
//---------------------------------------------------------------------------
/// Handles information associated with an input section
class InputSection {
    //---------------------------------------------------------------------------
    /// Writes the section to file (before relocations are applied)
    void writeSection(FDWrapper& outFile, Elf64_Off outSectOffset);
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// The header of the section
    Elf64_Shdr sectionHdr;
    //---------------------------------------------------------------------------
    /// weak_ptr to module for access to mapped memory
    std::weak_ptr<Module> modulePtr;
    //---------------------------------------------------------------------------
    /// weak_ptr to output section for access to name and index
    std::weak_ptr<OutputSection> outSectPtr;
    //---------------------------------------------------------------------------
    /// all the relocations that need to be applied to this section
    std::vector<Elf64_Rela> relocations;
    //---------------------------------------------------------------------------
    /// The offset of this input section within the ouput section
    size_t inSectOffset;
    //---------------------------------------------------------------------------
    /// The offset before the input section offset where padding begins
    size_t paddingOffset;
    //---------------------------------------------------------------------------
    /// Only filled if this input section is merged into another
    /// Holds for each byte the mapping of its original offset (r_offset) to its new position within the output section (inSectOffset+new offset)
    std::unordered_map<Elf64_Off, Elf64_Off> mergeRecords;
    //---------------------------------------------------------------------------
    /// If this section has been merged into another, all elements that remain in this section
    std::vector<char> remainingElements;
    //---------------------------------------------------------------------------
    InputSection(Elf64_Shdr& sectionHdr, const std::shared_ptr<Module>& module) : sectionHdr(sectionHdr), modulePtr(module), inSectOffset(0), paddingOffset(0) {}
    //---------------------------------------------------------------------------
    // An input section should not be moved or copied
    InputSection(InputSection&&) noexcept = delete;
    InputSection& operator=(InputSection&& other) noexcept = delete;
    InputSection(const InputSection&) = delete;
    InputSection& operator=(const InputSection&) = delete;
    //---------------------------------------------------------------------------
    /// Writea this input section into the output and perform its relocations
    void writeAndRelocate(Elf64_Addr shAddr, FDWrapper& outFile, Elf64_Off shOffset, GlobalOffsetTable& globOffTable, Elf64_Addr gotOffset);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif