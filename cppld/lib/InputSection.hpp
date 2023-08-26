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
struct OutputInfo;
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
    /// The index of the output section that this input section ends up in
    size_t OutSectIndex;
    //---------------------------------------------------------------------------
    InputSection(Elf64_Shdr& sectionHdr, std::shared_ptr<Module> module) : sectionHdr(sectionHdr), module(std::move(module)), OutSectOffset(0), OutSectIndex(0) {}
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
/// For storing a relocation section from which the individual relocations may be extracted
struct RelocationSection : public InputSection {
    //---------------------------------------------------------------------------
    using InputSection::InputSection;
    //---------------------------------------------------------------------------
    std::vector<Elf64_Rela> relocations;
    //---------------------------------------------------------------------------
    /// Extracts the individual relocations
    void processRelocationSection(OutputInfo& outputInfo, const std::unordered_map<Elf64_Xword, std::string_view>& symbolNames);
    //---------------------------------------------------------------------------
    /// Supported relocation types (without R_X86_64_REX_GOTPCRELX)
    static const std::unordered_set<size_t> supportedRelocs;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif