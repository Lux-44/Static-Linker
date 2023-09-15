#ifndef H_lib_OutputSegment
#define H_lib_OutputSegment
//---------------------------------------------------------------------------
#include <string>
#include <vector>
#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Models a segment of the output file with the names of its sections
struct OutputSegment {
    //---------------------------------------------------------------------------
    /// Program header for this segment
    Elf64_Phdr phdr;
    //---------------------------------------------------------------------------
    /// The index of the name of the first section of this segment
    size_t sectionNameIndex;
    //---------------------------------------------------------------------------
    /// The number of sections in this segment
    size_t sectionCount;
    //---------------------------------------------------------------------------
    /// Default construction
    OutputSegment() : phdr(Elf64_Phdr{PT_NULL, 0, 0, 0, 0, 0, 0, 0}) {}
    //---------------------------------------------------------------------------
    /// Construction with empty sections
    OutputSegment(Elf64_Phdr phdr) : phdr(phdr) {}
    //---------------------------------------------------------------------------
    /// Construction with existing sections
    OutputSegment(Elf64_Phdr phdr, size_t nameIndex, size_t nameCount) : phdr(phdr), sectionNameIndex(nameIndex), sectionCount(nameCount) {}
    //OutputSegment(Elf64_Phdr phdr, std::vector<std::string>& sections) : phdr(phdr), sections(sections) {}
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif