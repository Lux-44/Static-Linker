#include "lib/OutputInfo.hpp"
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
    sectionTable.outputShdrs.emplace_back(Elf64_Shdr{strTabIndex, SHT_SYMTAB, 0, 0, 0, 1 + locSymTable.getSymTabSize() + globSymTable.getSymTabSize(), sectionTable.getNumberOfSections() + 2, locSymTable.getSeparatorIndex(), 0, sizeof(Elf64_Sym)});
    strTabIndex += 8;
    /// Header for .strtab
    sectionTable.outputShdrs.emplace_back(Elf64_Shdr{strTabIndex, SHT_STRTAB, 0, 0, 0, locSymTable.getStrTabSize() + globSymTable.getStrTabSize(), 0, 0, 0, 0});
    strTabIndex += 8;
    /// Header for .shstrtab
    sectionTable.outputShdrs.emplace_back(Elf64_Shdr{strTabIndex, SHT_STRTAB, 0, 0, 0, strTabIndex + 1 + 10, 0, 0, 0, 0});
}
//---------------------------------------------------------------------------
} // namespace cppld