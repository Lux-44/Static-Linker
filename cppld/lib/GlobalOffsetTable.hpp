#ifndef H_lib_GlobalOffsetTable
#define H_lib_GlobalOffsetTable
//---------------------------------------------------------------------------
#include <cstdlib>
#include <vector>
#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Manages a global offset table
struct GlobalOffsetTable {
    //---------------------------------------------------------------------------
    /// Pairs of a relocation and its index in the got
    struct RelaWrapper {
        //---------------------------------------------------------------------------
        Elf64_Rela rela;
        //---------------------------------------------------------------------------
        size_t index;
        //---------------------------------------------------------------------------
        bool compRela(const Elf64_Rela& other) const
        // Returns true iff the relas are equal
        {
            return rela.r_offset == other.r_offset && rela.r_info == other.r_info && rela.r_addend == other.r_addend;
        }
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    /// The global offset table, first 3 entries are reserved as specified by the psABI
    std::vector<Elf64_Addr> got{0, 0, 0};
    //---------------------------------------------------------------------------
    /// Holds an entry for each entry in the table
    std::vector<RelaWrapper> gotRelIndex;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif