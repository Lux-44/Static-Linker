#ifndef H_lib_InputSection
#define H_lib_InputSection
//---------------------------------------------------------------------------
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
struct Module;
//---------------------------------------------------------------------------
/// Handles information associated with an input section
struct InputSection {
    //---------------------------------------------------------------------------
    /// The header of the section
    Elf64_Shdr sectionHdr;
    //---------------------------------------------------------------------------
    /// Needs weak_ptr to module for access to mapped memory
    std::weak_ptr<Module> module;
    //---------------------------------------------------------------------------
    /// The offset of this input section within the ouput section
    size_t OutSectOffset;
    //---------------------------------------------------------------------------
    std::vector<Elf64_Rela> relocations;
    //---------------------------------------------------------------------------
    /// The index of the output section that this input section ends up in
    size_t OutSectIndex;
    //---------------------------------------------------------------------------
    InputSection(Elf64_Shdr& sectionHdr, const std::shared_ptr<Module>& module) : sectionHdr(sectionHdr), module(module), OutSectOffset(0), OutSectIndex(0) {}
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif