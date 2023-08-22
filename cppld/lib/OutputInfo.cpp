#include "lib/OutputInfo.hpp"
#include <array>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
void OutputInfo::allocateTables() {
    //TODO is this okay or memory leaking
    // Allocate temporary memory for smytab, strtab, shstrtab
    //   symtab = TempMemory<Elf64_Sym>{locSymTable.getSymTabSize() + globSymTable.getSymTabSize()};
    // Extra byte for first null byte
    //   strtab = TempMemory<unsigned char>{1 + locSymTable.getStrTabSize() + globSymTable.getStrTabSize()};
    // Extra byte for first null byte
    // shstrtab = TempMemory<unsigned char>{1 + sectionTable.getShStrTabSize()};

    //TODO allocate got
}
//---------------------------------------------------------------------------
void OutputInfo::setOutHhdr() {
    //TODO missing entry, and phoff, and shoff
    outHdr = Elf64_Ehdr{{ELFMAG0,
                         ELFMAG1,
                         ELFMAG2,
                         ELFMAG3,
                         ELFCLASS64,
                         ELFDATA2LSB,
                         EV_CURRENT,
                         ELFOSABI_NONE,
                         0, 9, 0, 0, 0, 0, 0, 16},
                        ET_EXEC,
                        EM_NONE,
                        EV_CURRENT,
                        0,
                        0,
                        0,
                        0,
                        sizeof(Elf64_Ehdr),
                        sizeof(Elf64_Phdr),
                        static_cast<Elf64_Half>(pHdrs.size()),
                        sizeof(Elf64_Shdr),
                        static_cast<Elf64_Half>(sectionTable.outputShdrs.size()),
                        static_cast<Elf64_Half>(sectionTable.outputShdrs.size() - 1)};
}
//---------------------------------------------------------------------------
void OutputInfo::generateShdrs() {
    // Index 0
    sectionTable.outputShdrs.emplace_back(Elf64_Shdr{0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0});
    // Section header table strtab index
    Elf64_Word strTabIndex{1};
    for (auto& name : sectionTable.rOnlySections) {
        sectionTable.addShdr(name, strTabIndex);
    }
    for (auto& name : sectionTable.textSections) {
        sectionTable.addShdr(name, strTabIndex);
    }
    for (auto& name : sectionTable.dataSections) {
        sectionTable.addShdr(name, strTabIndex);
    }
    for (auto& name : sectionTable.tlsSections) {
        sectionTable.addShdr(name, strTabIndex);
    }
    for (auto& name : sectionTable.noAllocSections) {
        sectionTable.addShdr(name, strTabIndex);
    }
    // TODO missing address and offset and address align
    /// Header for .symtab
    sectionTable.outputShdrs.emplace_back(Elf64_Shdr{strTabIndex, SHT_SYMTAB, 0, 0, 0, 1 + locSymTable.getSymTabSize() + globSymTable.getSymTabSize(), static_cast<Elf64_Word>(sectionTable.outputShdrs.size() + 1), locSymTable.getSeparatorIndex(), 0, sizeof(Elf64_Sym)});
    strTabIndex += 8;
    /// Header for .strtab
    sectionTable.outputShdrs.emplace_back(Elf64_Shdr{strTabIndex, SHT_STRTAB, 0, 0, 0, locSymTable.getStrTabSize() + globSymTable.getStrTabSize(), 0, 0, 0, 0});
    strTabIndex += 8;
    /// Header for .shstrtab
    sectionTable.outputShdrs.emplace_back(Elf64_Shdr{strTabIndex, SHT_STRTAB, 0, 0, 0, strTabIndex + 1 + 10, 0, 0, 0, 0});
}
//---------------------------------------------------------------------------
void OutputInfo::generatePhdrs() {
    // R PHDR segment
    pHdrs.emplace_back(Elf64_Phdr{PT_PHDR, PF_R, 0, 0, 0, 0, 0, 0});
    // R LOAD segment, includes elf header
    pHdrs.emplace_back(Elf64_Phdr{PT_LOAD, PF_R, 0, 0, 0, 0, 0, 0});
    // RE LOAD segment, text
    pHdrs.emplace_back(Elf64_Phdr{PT_LOAD, PF_R & PF_X, 0, 0, 0, 0, 0, 0});
    // RW LOAD segment, data
    pHdrs.emplace_back(Elf64_Phdr{PT_LOAD, PF_R & PF_W, 0, 0, 0, 0, 0, 0});
    // R TLS segment
    pHdrs.emplace_back(Elf64_Phdr{PT_TLS, PF_R, 0, 0, 0, 0, 0, 0});
}
//---------------------------------------------------------------------------
} // namespace cppld