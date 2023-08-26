#include "lib/InputSection.hpp"
#include "lib/Module.hpp"
#include "lib/OutputInfo.hpp"
#include "lib/TempMemory.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
void RelocationSection::processRelocationSection(OutputInfo& outputInfo, const std::unordered_map<Elf64_Xword, std::string_view>& symbolNames)
// Extracts the individual relocations
{
    (void) outputInfo;
    (void) symbolNames;
    // Allocate memory
    TempMemory<Elf64_Rela> relocMemory{sectionHdr.sh_size};
    relocMemory.copyInto(static_cast<unsigned char*>(module.lock()->map) + sectionHdr.sh_offset, sectionHdr.sh_size);

    for (size_t i{0}; i < (sectionHdr.sh_size / sectionHdr.sh_entsize); ++i) {
        if (ELF64_R_TYPE(relocMemory[i].r_info) == R_X86_64_REX_GOTPCRELX) {
            // TODO needs got entry
        } else if (supportedRelocs.contains(ELF64_R_TYPE(relocMemory[i].r_info))) {
            // TODO look for undef
            //symbolNames[1] = "a";
            //   std::string_view symName{symbolNames[ELF64_R_SYM(relocMemory[i].r_info)]};
        } else {
            // TODO here be error
            // unsupported type
            return;
        }
        relocations.push_back(relocMemory[i]);
    }
}
//---------------------------------------------------------------------------
const std::unordered_set<size_t> RelocationSection::supportedRelocs{R_X86_64_64, R_X86_64_PC32, R_X86_64_PLT32, R_X86_64_32, R_X86_64_32S};
//---------------------------------------------------------------------------
} // namespace cppld
