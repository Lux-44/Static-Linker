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
    void assignSectionsNoLoad(size_t nameIndex, size_t nameCount, Elf64_Addr& offset);
    //  void assignSectionsNoLoad(const std::vector<std::string>& sections, Elf64_Addr& offset);
    //---------------------------------------------------------------------------
    /// Assigns addresses and offsets to a vector of sections
    void assignSectionsLoad(Elf64_Addr& vaddr, size_t nameIndex, size_t nameCount, Elf64_Addr& offset);
    //void assignSectionsLoad(Elf64_Addr& vaddr, const std::vector<std::string>& sections, Elf64_Addr& offset);
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// A structure for identifying a contiguous sequence of names in the output section names
    struct NameSegment {
        //---------------------------------------------------------------------------
        /// The starting index
        size_t nameIndex;
        //---------------------------------------------------------------------------
        /// The number of names
        size_t nameCount;
        //---------------------------------------------------------------------------
        NameSegment() : nameIndex(0), nameCount(0) {}
        //---------------------------------------------------------------------------
        NameSegment(size_t index, size_t size) : nameIndex(index), nameCount(size) {}
        //---------------------------------------------------------------------------
        /// Copy and movable
        NameSegment(NameSegment&&) noexcept = default;
        NameSegment& operator=(NameSegment&& other) noexcept = default;
        NameSegment(const NameSegment&) = default;
        NameSegment& operator=(const NameSegment&) = default;
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    /// The names of all ouput sections in the order they will appear in the output
    std::vector<std::string> outSectNames;
    //---------------------------------------------------------------------------
    /// Markers for segments within the vector of sections, not equivalent to output segments!
    /// R segment
    NameSegment rOnlySegment;
    /// RE text segment
    NameSegment textSegment;
    /// R tls segment
    NameSegment tlsSegment;
    /// RW global offset table segment
    NameSegment gotSegment;
    /// RW data segment (without tls and got)
    NameSegment dataSegment;
    /// no alloc segment
    NameSegment noAllocSegment;
    /// synthetic sections (symtab, strtab, shstrtab)
    NameSegment synthSegment;
    //---------------------------------------------------------------------------
    /// The final output shdrs mapped by their names
    std::unordered_map<std::string, Elf64_Shdr> outputShdrs;
    //---------------------------------------------------------------------------
    /// Names of synthetic sections and symbols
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
    /// The global offset table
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