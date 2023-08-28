#include "lib/InputSection.hpp"
#include "lib/Module.hpp"
#include "lib/OutputInfo.hpp"
#include "lib/TempMemory.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
void RelocationSection::processRelocationSection(OutputInfo& outputInfo, const std::unordered_map<Elf64_Xword, std::string>& symbolNames)
// Extracts the individual relocations
{
    (void) outputInfo;
    (void) symbolNames;
    // Allocate memory
    TempMemory<Elf64_Rela> relocMemory{sectionHdr.sh_size};
    if (module.expired()) {
        //TODO error state
        return;
    }
    relocMemory.copyInto(static_cast<unsigned char*>(module.lock()->map) + sectionHdr.sh_offset, sectionHdr.sh_size);

    for (size_t i{0}; i < (sectionHdr.sh_size / sectionHdr.sh_entsize); ++i) {
        if (ELF64_R_TYPE(relocMemory[i].r_info) == R_X86_64_REX_GOTPCRELX) {
            // TODO needs got entry
        } else if (supportedRelocs.contains(ELF64_R_TYPE(relocMemory[i].r_info))) {
            // TODO look for undef
            if (module.expired()) {
                //TODO error state
                return;
            }
            std::string symName{module.lock()->symbolNames[ELF64_R_SYM(relocMemory[i].r_info)]};
            if (outputInfo.globSymTable.symbolTable.contains(symName)) {
                if (outputInfo.globSymTable.symbolTable[symName]->definition.st_shndx == SHN_UNDEF) {
                    // TODO here be error
                }
            }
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
