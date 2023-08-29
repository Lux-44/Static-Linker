#include "lib/OutputInfo.hpp"
#include <fcntl.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
// TODO when is this called
void OutputInfo::generateShdrs()
// Generates the output section headers, requires information from the symbol tables
{
    shstrtab.push_back('\0');
    //TODO how about no
    sectionTable.outputShdrs[""] = Elf64_Shdr{0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0};

    for (auto& name : sectionTable.rOnlySections) {
        sectionTable.addOutputShdr(name, shstrtab);
    }
    for (auto& name : sectionTable.textSections) {
        sectionTable.addOutputShdr(name, shstrtab);
    }
    for (auto& name : sectionTable.tlsSections) {
        sectionTable.addOutputShdr(name, shstrtab);
    }
    for (auto& name : sectionTable.dataSections) {
        sectionTable.addOutputShdr(name, shstrtab);
    }
    for (auto& name : sectionTable.noAllocSections) {
        sectionTable.addOutputShdr(name, shstrtab);
    }
    /// Header for .symtab
    Elf64_Word strtabInd{static_cast<Elf64_Word>(sectionTable.outputShdrs.size() + 1)};
    sectionTable.outputShdrs[".symtab"] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_SYMTAB, 0, 0, 0, sizeof(Elf64_Sym) + locSymTable.getSymTabSize() + globSymTable.getSymTabSize(), strtabInd, static_cast<Elf64_Word>(locSymTable.getSymTabSize() + 1), alignof(Elf64_Sym), sizeof(Elf64_Sym)};
    for (auto& ch : ".symtab") {
        shstrtab.push_back(ch);
    }
    shstrtab.push_back('\0');
    /// Header for .strtab
    sectionTable.outputShdrs[".strtab"] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_STRTAB, 0, 0, 0, locSymTable.getStrTabSize() + globSymTable.getStrTabSize(), 0, 0, 1, 0};
    for (auto& ch : ".strtab") {
        shstrtab.push_back(ch);
    }
    shstrtab.push_back('\0');
    /// Header for .shstrtab
    sectionTable.outputShdrs[".shstrtab"] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_STRTAB, 0, 0, 0, shstrtab.size() + 10, 0, 0, 1, 0};
    for (auto& ch : ".shstrtab") {
        shstrtab.push_back(ch);
    }
    shstrtab.push_back('\0');
}
//---------------------------------------------------------------------------
void OutputInfo::adjustSymbols() {
    locSymTable.adjustSymbols(sectionTable.outputShdrs);
    globSymTable.adjustSymbols(sectionTable.outputShdrs);
}
//---------------------------------------------------------------------------
void OutputInfo::writeOutputFile(const std::string& fileName, std::string& entry)
// Open the output file and write individual components
{
    FDWrapper outFile{fileName, O_CREAT | O_WRONLY};
    // ELF header is written last
    lseek(outFile.fd, sizeof(Elf64_Ehdr), SEEK_SET);

    // Write phdrs
    for (auto& outSeg : sectionTable.pHdrs) {
        if (outSeg.phdr.p_type != PT_NULL) {
            write(outFile.fd, &outSeg.phdr, sizeof(Elf64_Phdr));
        }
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
    std::vector<unsigned char> strtab;
    locSymTable.writeSymTab(outFile, strtab);
    globSymTable.writeSymTab(outFile, strtab);

    // Write strtab
    lseek(outFile.fd, sectionTable.outputShdrs[".strtab"].sh_offset, SEEK_SET);
    write(outFile.fd, &strtab[0], strtab.size());

    // Write shstrtab
    lseek(outFile.fd, sectionTable.outputShdrs[".shstrtab"].sh_offset, SEEK_SET);
    write(outFile.fd, &shstrtab[0], shstrtab.size());

    auto shoff{lseek(outFile.fd, 0, SEEK_CUR)};
    // Write section headers
    writeShdrs(outFile);

    // Write ELF header
    writeEhdr(outFile, shoff, entry);
}
//---------------------------------------------------------------------------
void OutputInfo::writeShdrs(FDWrapper& outFile)
// Writes the shdrs to the file
{
    Elf64_Shdr nullShdr{0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0};
    write(outFile.fd, &nullShdr, sizeof(Elf64_Shdr));
    for (auto& name : sectionTable.rOnlySections) {
        write(outFile.fd, &sectionTable.outputShdrs[name], sizeof(Elf64_Shdr));
    }
    for (auto& name : sectionTable.textSections) {
        write(outFile.fd, &sectionTable.outputShdrs[name], sizeof(Elf64_Shdr));
    }
    for (auto& name : sectionTable.tlsSections) {
        write(outFile.fd, &sectionTable.outputShdrs[name], sizeof(Elf64_Shdr));
    }
    for (auto& name : sectionTable.dataSections) {
        write(outFile.fd, &sectionTable.outputShdrs[name], sizeof(Elf64_Shdr));
    }
    for (auto& name : sectionTable.noAllocSections) {
        write(outFile.fd, &sectionTable.outputShdrs[name], sizeof(Elf64_Shdr));
    }
    write(outFile.fd, &sectionTable.outputShdrs[".symtab"], sizeof(Elf64_Shdr));
    write(outFile.fd, &sectionTable.outputShdrs[".strtab"], sizeof(Elf64_Shdr));
    write(outFile.fd, &sectionTable.outputShdrs[".shstrtab"], sizeof(Elf64_Shdr));
}
//---------------------------------------------------------------------------
void OutputInfo::writeEhdr(FDWrapper& outFile, size_t shoff, std::string& entry)
// Generates and writes the ELF header of the file
{
    auto entrAddr{globSymTable.getEntryAddr(entry)};

    //TODO missing entry and shoff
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
                                   entrAddr, //entry
                                   sectionTable.pHdrs[0].phdr.p_offset, //phoff
                                   shoff, //shoff
                                   0,
                                   sizeof(Elf64_Ehdr),
                                   sizeof(Elf64_Phdr),
                                   static_cast<Elf64_Half>(sectionTable.phdrNum),
                                   sizeof(Elf64_Shdr),
                                   static_cast<Elf64_Half>(sectionTable.outputShdrs.size()),
                                   static_cast<Elf64_Half>(sectionTable.outputShdrs.size() - 1)};
    // Write ehdr
    lseek(outFile.fd, 0, SEEK_SET);
    write(outFile.fd, &outHdr, sizeof(Elf64_Ehdr));
}
//---------------------------------------------------------------------------
} // namespace cppld