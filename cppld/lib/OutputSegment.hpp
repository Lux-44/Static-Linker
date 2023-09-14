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
    size_t nameIndex;
    size_t nameCount;
    //---------------------------------------------------------------------------
    /// Names of all sections that belong to this segment
    // std::vector<std::string> sections;
    //---------------------------------------------------------------------------
    /// Default construction
    OutputSegment() : phdr(Elf64_Phdr{PT_NULL, 0, 0, 0, 0, 0, 0, 0}) {}
    //---------------------------------------------------------------------------
    /// Construction with empty sections
    OutputSegment(Elf64_Phdr phdr) : phdr(phdr) {}
    //---------------------------------------------------------------------------
    /// Construction with existing sections
    OutputSegment(Elf64_Phdr phdr, size_t nameIndex, size_t nameCount) : phdr(phdr), nameIndex(nameIndex), nameCount(nameCount) {}
    //OutputSegment(Elf64_Phdr phdr, std::vector<std::string>& sections) : phdr(phdr), sections(sections) {}
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif