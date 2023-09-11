#ifndef H_lib_GlobalOffsetTable
#define H_lib_GlobalOffsetTable
//---------------------------------------------------------------------------
#include <cstdlib>
#include <vector>
#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
struct GlobalOffsetTable {
    //---------------------------------------------------------------------------
    /// Pairs of a relocation and its index in the got
    struct RelaWrapper {
        //---------------------------------------------------------------------------
        Elf64_Rela rela;
        size_t index;

        bool compRela(const Elf64_Rela& other) const {
            return rela.r_offset == other.r_offset && rela.r_info == other.r_info && rela.r_addend == other.r_addend;
        }
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    /// The global offset table, first 3 entries are reserved
    std::vector<Elf64_Addr> got{0, 0, 0};
    //---------------------------------------------------------------------------
    std::vector<RelaWrapper> gotRelIndex;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif