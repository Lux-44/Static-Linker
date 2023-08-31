#ifndef H_lib_InputSection
#define H_lib_InputSection
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/GlobalOffsetTable.hpp"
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
    std::vector<Elf64_Rela> relocations;
    //---------------------------------------------------------------------------
    std::string outSectName;
    //---------------------------------------------------------------------------
    /// The offset of this input section within the ouput section
    size_t inSectOffset;
    //---------------------------------------------------------------------------
    /// The index of the output section that this input section ends up in
    size_t outSectIndex;
    //---------------------------------------------------------------------------
    InputSection(Elf64_Shdr& sectionHdr, const std::shared_ptr<Module>& module) : sectionHdr(sectionHdr), module(module), inSectOffset(0), outSectIndex(0) {}
    //---------------------------------------------------------------------------
    /// Write this input section into the output and perform its relocations
    void writeAndRelocate(FDWrapper& outFile, Elf64_Off shOffset, GlobalOffsetTable& globOffTable, Elf64_Off gotOffset);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif