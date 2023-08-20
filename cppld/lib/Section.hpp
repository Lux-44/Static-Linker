#ifndef H_lib_Section
#define H_lib_Section
//---------------------------------------------------------------------------
#include "lib/TempMemory.hpp"
#include <cstdlib>
#include <unordered_set>
#include <vector>
#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
struct OutputInfo;
/// A wrapper for a section header and associated information
struct Section {
    /// TODO weak ptr to module
    //---------------------------------------------------------------------------
    /// The header of the section
    Elf64_Shdr sectionHdr;
    //---------------------------------------------------------------------------
    Section(Elf64_Shdr& sectionHdr) : sectionHdr(sectionHdr) {}
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
/// For storing a relocation section from which the individual relocations may be extracted
struct RelocationSection : public Section {
    //---------------------------------------------------------------------------
    std::vector<Elf64_Rela> relocations;
    //---------------------------------------------------------------------------
    using Section::Section;
    //---------------------------------------------------------------------------
    /// Extracts the individual relocations
    void processRelocationSection(OutputInfo& outputInfo, TempMemory<Elf64_Rela>& relocMemory);
    //---------------------------------------------------------------------------
    /// Supported relocation types (without R_X86_64_REX_GOTPCRELX)
    static const std::unordered_set<size_t> supportedRelocs;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif