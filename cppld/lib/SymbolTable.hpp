#ifndef H_lib_SymbolTable
#define H_lib_SymbolTable
//---------------------------------------------------------------------------
#include <memory>
#include <string>
#include <unordered_map>
#include <elf.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
class SymbolTable {
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    struct SymbolDef {
        enum class Binding {
            WEAK,
            GLOBAL
        };
        enum class Status {
            DEFINED,
            UNDEFINED
        };

        Status status;
        Binding binding;
        Elf64_Sym symbolDef;
        /// The default symbol definition is weak and undefined
        SymbolDef() : status(Status::UNDEFINED), binding(Binding::WEAK) {}
    };
    //---------------------------------------------------------------------------
    struct SymbolRef {
        Elf64_Sym symbolRef;
        std::unique_ptr<SymbolDef> symbolDef;

        SymbolRef() = default;

        SymbolRef(SymbolRef&&) noexcept = default;
        SymbolRef& operator=(SymbolRef&& other) noexcept = default;

        SymbolRef(const SymbolRef&) = delete;
        SymbolRef& operator=(const SymbolRef&) = delete;
    };
    //---------------------------------------------------------------------------
    //private:
    //---------------------------------------------------------------------------
    std::unordered_map<std::string, SymbolDef> symbolTable;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif