#ifndef H_lib_SectionTable
#define H_lib_SectionTable
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
#include "lib/GlobalOffsetTable.hpp"
#include "lib/InputSection.hpp"
#include <array>
#include <memory>
#include <unordered_map>
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Handles the input sections
class SectionTable {
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Holds size and alignment of an output section
    struct SectSizeAlign {
        //---------------------------------------------------------------------------
        /// sum of sizes according to the input section headers
        Elf64_Xword size;
        Elf64_Xword align;
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    struct OutputSegment {
        //---------------------------------------------------------------------------
        // Program header for this segment
        Elf64_Phdr phdr;
        // Names of all sections that belong to this segment
        std::vector<std::string> sections;
        //---------------------------------------------------------------------------
        /// Default construction
        OutputSegment() : phdr(Elf64_Phdr{PT_NULL, 0, 0, 0, 0, 0, 0, 0}) {}
        /// Construction with empty sections
        OutputSegment(Elf64_Phdr phdr) : phdr(phdr) {}
        /// Construction with existing sections
        OutputSegment(Elf64_Phdr phdr, std::vector<std::string>& sections) : phdr(phdr), sections(sections) {}
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    private:
    //---------------------------------------------------------------------------
    /// Mapping of all output section names to their input sections
    std::unordered_map<std::string, std::vector<std::shared_ptr<InputSection>>> inputSections;
    //---------------------------------------------------------------------------
    /// Mapping of all output section names to their flags
    std::unordered_map<std::string, Elf64_Xword> sectionFlags;
    //---------------------------------------------------------------------------
    /// Adds the section, returns false on incompatible flags
    bool addInputSection(std::shared_ptr<InputSection>& section, std::string& sectionName);
    //---------------------------------------------------------------------------
    /// Assigns offset within output section to input sections, returns the size and alignment of the output section
    SectSizeAlign iterateInputSections(std::string& sectionName, size_t index);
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
    /// A maximum of 6 program headers will be generated and their order is fixed
    /// Unnecessary headers are indicated by being left default
    std::array<SectionTable::OutputSegment, 6> pHdrs;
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
    /// Sorts and groups the sections depending on their flags
    void sortSections();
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
    /// Assigns addresses, offsets, and sizes to a PT_LOAD segment
    void assignLoadSegment(Elf64_Addr& vaddr, OutputSegment& segment, Elf64_Addr& offset);
    //---------------------------------------------------------------------------
    /// Assigns offsets to a vector of sections
    void assignSectionsNoLoad(const std::vector<std::string>& sections, Elf64_Addr& offset);
    //---------------------------------------------------------------------------
    /// Assigns addresses and offsets to a vector of sections
    void assignSectionsLoad(Elf64_Addr& vaddr, const std::vector<std::string>& sections, Elf64_Addr& offset);
    //---------------------------------------------------------------------------
    /// Writes a single output section to the file
    void writeOutputSection(FDWrapper& outFile, std::string& name);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif