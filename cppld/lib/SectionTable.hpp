#ifndef H_lib_SectionTable
#define H_lib_SectionTable
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/GlobalOffsetTable.hpp"
#include "lib/OutputSection.hpp"
#include "lib/OutputSegment.hpp"
#include <array>
#include <thread>
#include <unordered_map>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Handles the input and output sections
class SectionTable {
    //---------------------------------------------------------------------------
    static const Elf64_Addr initVaddr{0x400000};
    //---------------------------------------------------------------------------
    static const Elf64_Xword pageSize{0x1000};
    //---------------------------------------------------------------------------
    /// Mapping of all output section names to their input sections
    std::unordered_map<std::string, std::shared_ptr<OutputSection>> sectionMapping;
    //---------------------------------------------------------------------------
    /// Adds the section, returns false on incompatible flags
    bool addInputSection(std::shared_ptr<InputSection>& section, std::string& sectionName);
    //---------------------------------------------------------------------------
    /// Assigns addresses, offsets, and sizes to a PT_LOAD segment
    void assignLoadSegment(Elf64_Addr& vaddr, OutputSegment& segment, Elf64_Addr& offset);
    //---------------------------------------------------------------------------
    /// Assigns offsets to a vector of sections
    void assignSectionsNoLoad(const std::vector<std::string>& sections, Elf64_Addr& offset);
    //---------------------------------------------------------------------------
    /// Assigns addresses and offsets to a vector of sections
    void assignSectionsLoad(Elf64_Addr& vaddr, const std::vector<std::string>& sections, Elf64_Addr& offset);
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// The names of the section headers grouped by type in the order as they will appear in the output
    /// R segment that will also include elf header
    std::vector<std::string> rOnlySections;
    /// RE text segment
    std::vector<std::string> textSections;
    /// R segment of sections with SHF_TLS (.tdata belongs in data segment)
    std::vector<std::string> tlsSections;
    /// RW data segment (hypothetically RWX would also end up in here)
    std::vector<std::string> dataSections;
    /// sections without alloc flag, excluding symtab, strtab, shstrtab
    std::vector<std::string> noAllocSections;
    //---------------------------------------------------------------------------
    /// The final output shdrs mapped by their names
    std::unordered_map<std::string, Elf64_Shdr> outputShdrs;
    //---------------------------------------------------------------------------
    /// The name of the symtab section
    std::string symtabName{".symtab"};
    /// The name of the strtab section
    std::string strtabName{".strtab"};
    /// The name of the shstrtab section
    std::string shstrtabName{".shstrtab"};
    /// The name of the got section
    std::string gotSectName{".got"};
    /// The name of its associated symbol
    std::string gotSymName{"_GLOBAL_OFFSET_TABLE_"};
    //---------------------------------------------------------------------------
    /// A maximum of 7 program headers will be generated and their order is fixed
    /// PHDR, R LOAD for PHDR, (R LOAD), (RE LOAD), (RW LOAD), (R TLS), RW GNU_STACK
    std::array<OutputSegment, 7> pHdrs;
    //---------------------------------------------------------------------------
    /// The number of actually generated program headers
    size_t phdrNum;
    //---------------------------------------------------------------------------
    GlobalOffsetTable globOffTable;
    //---------------------------------------------------------------------------
    /// Adds the section, returns false in case of incompatible or invalid flags
    bool sortInputSection(std::shared_ptr<InputSection>& section, std::string_view sectionName);
    //---------------------------------------------------------------------------
    /// Returns the size of the string table needed for this section header table in byte (missing first null byte)
    size_t getShStrTabSize();
    //---------------------------------------------------------------------------
    /// Sorts and groups the input sections depending on their flags
    void groupSections();
    //---------------------------------------------------------------------------
    /// Adds a single output Shdr taking necessary info the corresponding input section
    void addOutputShdr(std::string& name, std::vector<unsigned char>& shstrtab);
    //---------------------------------------------------------------------------
    /// Generates the needed program headers (missing offset, vaddr, paddr, filesz, memsz)
    void generatePhdrs();
    //---------------------------------------------------------------------------
    /// Assigns addresses, offsets, and sizes to already sorted program and section headers
    void assignAddresses();
    //---------------------------------------------------------------------------
    /// Writes a single output section to the file
    void writeOutputSection(FDWrapper& outFile, std::vector<std::thread>& threadPool, std::string& name);
    //---------------------------------------------------------------------------
    /// Writes the shdrs to the file
    void writeShdrs(FDWrapper& outFile);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif