#include "lib/OutputInfo.hpp"
#include <fcntl.h>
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
void OutputInfo::generateShdrs()
// Generates the output section headers, requires information from the symbol tables
{
    // TODO write shstrtab
    // Index 0
    sectionTable.outputShdrs[""] = Elf64_Shdr{0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0};
    // Section header table strtab index
    Elf64_Word strTabIndex{1};
    for (auto& name : sectionTable.rOnlySections) {
        sectionTable.addOutputShdr(name, strTabIndex);
    }
    for (auto& name : sectionTable.textSections) {
        sectionTable.addOutputShdr(name, strTabIndex);
    }
    for (auto& name : sectionTable.tlsSections) {
        sectionTable.addOutputShdr(name, strTabIndex);
    }
    for (auto& name : sectionTable.dataSections) {
        sectionTable.addOutputShdr(name, strTabIndex);
    }
    for (auto& name : sectionTable.noAllocSections) {
        sectionTable.addOutputShdr(name, strTabIndex);
    }
    /// Header for .symtab
    sectionTable.outputShdrs[".symtab"] = Elf64_Shdr{strTabIndex, SHT_SYMTAB, 0, 0, 0, 1 + locSymTable.getSymTabSize() + globSymTable.getSymTabSize(), static_cast<Elf64_Word>(sectionTable.outputShdrs.size() + 1), locSymTable.getSeparatorIndex(), 0, sizeof(Elf64_Sym)};
    strTabIndex += 8;
    /// Header for .strtab
    sectionTable.outputShdrs[".strtab"] = Elf64_Shdr{strTabIndex, SHT_STRTAB, 0, 0, 0, locSymTable.getStrTabSize() + globSymTable.getStrTabSize(), 0, 0, 0, 0};
    strTabIndex += 8;
    /// Header for .shstrtab
    // TODO missing size
    sectionTable.outputShdrs[".shstrtab"] = Elf64_Shdr{strTabIndex, SHT_STRTAB, 0, 0, 0, strTabIndex + 1 + 10, 0, 0, 0, 0};
}
//---------------------------------------------------------------------------
void OutputInfo::writeOutputFile(const std::string& fileName)
// Open the output file and write individual components
{
    FDWrapper outFile{fileName, O_CREAT | O_WRONLY};
    //ELF header is written last
    lseek(outFile.fd, sizeof(Elf64_Ehdr), SEEK_SET);

    // Write phdrs
    for (auto& phdr : sectionTable.pHdrs) {
        write(outFile.fd, &phdr, sizeof(Elf64_Phdr));
    }

    // Write sections
    for (auto& name : sectionTable.rOnlySections) {
        sectionTable.writeOutputSection(outFile, name);
    }
    for (auto& name : sectionTable.textSections) {
        sectionTable.writeOutputSection(outFile, name);
    }
    for (auto& name : sectionTable.tlsSections) {
        sectionTable.writeOutputSection(outFile, name);
    }
    for (auto& name : sectionTable.dataSections) {
        sectionTable.writeOutputSection(outFile, name);
    }
    for (auto& name : sectionTable.noAllocSections) {
        sectionTable.writeOutputSection(outFile, name);
    }

    // Write symtab
    lseek(outFile.fd, sectionTable.outputShdrs[".symtab"].sh_offset, SEEK_SET);
    locSymTable.writeSymTab(outFile);
    globSymTable.writeSymTab(outFile);

    // Write strtab
    lseek(outFile.fd, sectionTable.outputShdrs[".strtab"].sh_offset, SEEK_SET);
    locSymTable.writeStrTab(outFile, 0);
    globSymTable.writeStrTab(outFile, locSymTable.getStrTabSize());

    // Write shstrtab
    lseek(outFile.fd, sectionTable.outputShdrs[".shstrtab"].sh_offset, SEEK_SET);

    // Write section headers
    //TODO first null byte
    std::string nullByte{0};
    write(outFile.fd, &nullByte, 1);
    for (auto& name : sectionTable.rOnlySections) {
        write(outFile.fd, &name, name.size());
        write(outFile.fd, &nullByte, 1);
    }
    for (auto& name : sectionTable.textSections) {
        write(outFile.fd, &name, name.size());
        write(outFile.fd, &nullByte, 1);
    }
    for (auto& name : sectionTable.tlsSections) {
        write(outFile.fd, &name, name.size());
        write(outFile.fd, &nullByte, 1);
    }
    for (auto& name : sectionTable.dataSections) {
        write(outFile.fd, &name, name.size());
        write(outFile.fd, &nullByte, 1);
    }
    for (auto& name : sectionTable.noAllocSections) {
        write(outFile.fd, &name, name.size());
        write(outFile.fd, &nullByte, 1);
    }
    write(outFile.fd, ".symtab", 7);
    write(outFile.fd, &nullByte, 1);
    write(outFile.fd, "strtab", 7);
    write(outFile.fd, &nullByte, 1);
    write(outFile.fd, ".shstrtab", 9);
    write(outFile.fd, &nullByte, 1);

    writeOutHdr(outFile);
}
//---------------------------------------------------------------------------
void OutputInfo::writeOutHdr(FDWrapper& outFile)
// Generates and writes the ELF header of the file
{
    //TODO missing entry, and phoff, and shoff
    Elf64_Ehdr outHdr = Elf64_Ehdr{{ELFMAG0,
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
                                   static_cast<Elf64_Half>(sectionTable.getNumPhdrs()),
                                   sizeof(Elf64_Shdr),
                                   static_cast<Elf64_Half>(sectionTable.outputShdrs.size()),
                                   static_cast<Elf64_Half>(sectionTable.outputShdrs.size() - 1)};
    // Write ehdr
    lseek(outFile.fd, 0, SEEK_SET);
    write(outFile.fd, &outHdr, sizeof(Elf64_Ehdr));
}
//---------------------------------------------------------------------------
} // namespace cppld