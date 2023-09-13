#ifndef H_lib_OutputSection
#define H_lib_OutputSection
//---------------------------------------------------------------------------
#include "lib/InputSection.hpp"
#include <memory>
#include <vector>
#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Handles the information associated with a section
class OutputSection : public std::enable_shared_from_this<OutputSection> {
    //---------------------------------------------------------------------------
    /// Merges input section at srcIndex into section at destIndex
    bool mergeSections(size_t destIndex, size_t srcIndex);
    //---------------------------------------------------------------------------
    /// Merges input section at srcIndex into section at destIndex (SHF_STRINGS)
    bool mergeStringSections(size_t destIndex, size_t srcIndex);
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Input sections that will form an output section
    std::vector<std::shared_ptr<InputSection>> inSects;
    //---------------------------------------------------------------------------
    /// Mapping of flags to index of previously seen merge input sections
    std::unordered_multimap<Elf64_Xword, size_t> mergeOptions;
    //---------------------------------------------------------------------------
    /// Flags of the section, obtained by AND across all input sections that end up in it
    Elf64_Xword flags;
    //---------------------------------------------------------------------------
    /// Type of the section
    Elf64_Word type;
    //---------------------------------------------------------------------------
    /// Sum of sizes according to the input section headers
    Elf64_Xword size;
    //---------------------------------------------------------------------------
    /// Max alignment requirement of input sections
    Elf64_Xword align;
    //---------------------------------------------------------------------------
    /// If all input sections have the same entsize, it is used in the output
    Elf64_Xword entsize;
    //---------------------------------------------------------------------------
    std::string outSectName;
    //---------------------------------------------------------------------------
    size_t outSectIndex;
    //---------------------------------------------------------------------------
    OutputSection() = default;
    //---------------------------------------------------------------------------
    OutputSection(Elf64_Xword flags, Elf64_Word type, std::string& outSectName) : flags(flags), type(type), size(0), align(0), entsize(0), outSectName(outSectName) {}
    //---------------------------------------------------------------------------
    /// Process the last added input section
    bool processInSectBack();
    //---------------------------------------------------------------------------
    /// Writes a single output section to the file
    void writeOutput(FDWrapper& outFile, Elf64_Shdr& outShdr, GlobalOffsetTable& globOffTable, Elf64_Addr gotOffset);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif