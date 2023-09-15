#ifndef H_lib_SymbolDef
#define H_lib_SymbolDef
//---------------------------------------------------------------------------
#include "lib/InputSection.hpp"
#include <memory>
#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Models the status of a symbol's definition
struct SymbolDef {
    //---------------------------------------------------------------------------
    /// The symbol definition
    Elf64_Sym definition;
    //---------------------------------------------------------------------------
    /// Pointer to the section it is relative to
    std::shared_ptr<InputSection> section;
    //---------------------------------------------------------------------------
    /// True iff the symbol has been only weakly defined, due to global references the definition may not reflect this
    bool weakDef;
    //---------------------------------------------------------------------------
    /// The default symbol definition is weak and undefined with all other attributes set to 0
    SymbolDef() : definition({0, ELF64_ST_INFO(STB_WEAK, STT_NOTYPE), STV_DEFAULT, SHN_UNDEF, 0, 0}), weakDef(false) {}
    //---------------------------------------------------------------------------
    SymbolDef(Elf64_Sym& definition, std::shared_ptr<InputSection>& section) : definition(definition), section(section), weakDef(false) {}
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------

#endif