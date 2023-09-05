#ifndef H_lib_SectionInfo
#define H_lib_SectionInfo
//---------------------------------------------------------------------------
#include "lib/InputSection.hpp"
#include <memory>
#include <unordered_set>
#include <vector>
#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Handles the information associated with a section
struct SectionInfo {
    //---------------------------------------------------------------------------
    /// Input sections that will form an output section
    std::vector<std::shared_ptr<InputSection>> inSects;
    //---------------------------------------------------------------------------
    /// Flags of the section, SHF_MERGE is set iff this object is of type MergeSectionInfo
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
    SectionInfo() = default;
    //---------------------------------------------------------------------------
    SectionInfo(Elf64_Xword flags, Elf64_Word type) : flags(flags), type(type), size(0), align(0) {}
    //---------------------------------------------------------------------------
    virtual ~SectionInfo() = default;
    //---------------------------------------------------------------------------
    /// Assigns offset within output section to input sections
    virtual void iterateInputSections(std::string& sectionName, size_t index);
    //---------------------------------------------------------------------------
    /// Writes a single output section to the file
    virtual bool writeOutput(FDWrapper& outFile, Elf64_Shdr& outShdr, GlobalOffsetTable& globOffTable, Elf64_Off gotOffset);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
/// Holds the information associated with a section that has the SHF_MERGE flag
/*struct MergeSectionInfo : public SectionInfo {
    //---------------------------------------------------------------------------
    /// The size of each entry, has to be uniform for all input sections
    Elf64_Xword entsize;
    //---------------------------------------------------------------------------
    /// The entries which have been merged, each one stored as a vector of char
    std::vector<std::vector<char>> mergedEntries;
    //---------------------------------------------------------------------------
    MergeSectionInfo() = default;
    //---------------------------------------------------------------------------
    MergeSectionInfo(Elf64_Xword flags, Elf64_Word type, Elf64_Xword entsize) : SectionInfo(flags, type), entsize(entsize) {}
    //---------------------------------------------------------------------------
    void iterateInputSections(std::string& sectionName, size_t index) override;
    //---------------------------------------------------------------------------
    /// Writes a single output section to the file
    bool writeOutput(FDWrapper& outFile, Elf64_Shdr& outShdr, GlobalOffsetTable& globOffTable, Elf64_Off gotOffset) override;
    //---------------------------------------------------------------------------
};*/
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif