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
} // namespace cppld