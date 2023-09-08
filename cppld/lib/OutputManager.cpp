#include "lib/OutputManager.hpp"
#include <cassert>
#include <iostream>
#include <thread>
#include <fcntl.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace { // Helper functions
//---------------------------------------------------------------------------
void concatVectorString(std::vector<unsigned char>& vec, std::string& str)
// Concatenates string chars + terminating null byte onto vector of unsigned chars
{
    for (auto& ch : str) {
        vec.push_back(ch);
    }
    vec.push_back('\0');
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
void OutputManager::writeShdrs(FDWrapper& outFile)
// Writes the shdrs to the file
{
    Elf64_Shdr nullShdr{0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0};
    //assert(sectionTable.outputShdrs.contains(""));
    write(outFile.fd, &nullShdr, sizeof(Elf64_Shdr));
    // write(outFile.fd, &sectionTable.outputShdrs[""], sizeof(Elf64_Shdr));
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
    if (sectionTable.outputShdrs.contains(".got")) {
        write(outFile.fd, &sectionTable.outputShdrs[".got"], sizeof(Elf64_Shdr));
    }
    for (auto& name : sectionTable.noAllocSections) {
        write(outFile.fd, &sectionTable.outputShdrs[name], sizeof(Elf64_Shdr));
    }
    assert((sectionTable.outputShdrs.contains(".symtab")) && "No shdr .symtab found");
    write(outFile.fd, &sectionTable.outputShdrs[".symtab"], sizeof(Elf64_Shdr));
    assert((sectionTable.outputShdrs.contains(".strtab")) && "No shdr .strtab found");
    write(outFile.fd, &sectionTable.outputShdrs[".strtab"], sizeof(Elf64_Shdr));
    assert((sectionTable.outputShdrs.contains(".shstrtab")) && "No shdr .shstrtab found");
    write(outFile.fd, &sectionTable.outputShdrs[".shstrtab"], sizeof(Elf64_Shdr));
}
//---------------------------------------------------------------------------
bool OutputManager::writeEhdr(FDWrapper& outFile, size_t shoff, std::string& entry)
// Generates and writes the ELF header of the file
{
    auto entryAddr{globSymTable.getEntryAddr(entry)};
    if (entryAddr == 0) {
        std::cerr << "ERROR: could not find entry symbol " << entry << std::endl;
        return false;
    }

    Elf64_Ehdr outHdr = Elf64_Ehdr{{ELFMAG0, ELFMAG1, ELFMAG2, ELFMAG3, ELFCLASS64, ELFDATA2LSB, EV_CURRENT, ELFOSABI_NONE, 0, 0, 0, 0, 0, 0, 0, 0},
                                   ET_EXEC,
                                   EM_X86_64,
                                   EV_CURRENT,
                                   entryAddr, //entry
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
    return true;
}
//---------------------------------------------------------------------------
bool OutputManager::generateShdrs()
// Generates the output section headers, requires information from the symbol tables
{
    // Generate shdrs in order
    shstrtab.push_back('\0');
    sectionTable.outputShdrs[""] = Elf64_Shdr{0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0};

    for (auto& name : sectionTable.rOnlySections) {
        if (!sectionTable.addOutputShdr(name, shstrtab)) {
            return false;
        }
    }
    for (auto& name : sectionTable.textSections) {
        if (!sectionTable.addOutputShdr(name, shstrtab)) {
            return false;
        }
    }
    for (auto& name : sectionTable.tlsSections) {
        if (!sectionTable.addOutputShdr(name, shstrtab)) {
            return false;
        }
    }
    for (auto& name : sectionTable.dataSections) {
        if (!sectionTable.addOutputShdr(name, shstrtab)) {
            return false;
        }
    }

    // Header for GOT only if at least one relocation requires it
    if (!sectionTable.globOffTable.gotRelIndex.empty()) {
        std::cout << "haiii we need a got" << std::endl;
        // Add a symbol that points to the .got
        std::string gotSymName{"_GLOBAL_OFFSET_TABLE_"};
        Elf64_Sym gotSym{0, ELF64_ST_INFO(STB_LOCAL, STT_OBJECT), STV_DEFAULT, static_cast<Elf64_Half>(sectionTable.outputShdrs.size()), 0, sectionTable.globOffTable.got.size()};
        std::shared_ptr<InputSection> sectPtr;
        locSymTable.addSymbol(gotSymName, gotSym, sectPtr);

        // Add a .got shdr
        std::string gotName{".got"};
        sectionTable.outputShdrs[gotName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_PROGBITS, 0, 0, 0, sectionTable.globOffTable.got.size() * sizeof(Elf64_Addr), 0, 0, alignof(Elf64_Addr), sizeof(Elf64_Addr)};
        concatVectorString(shstrtab, gotName);
    }

    for (auto& name : sectionTable.noAllocSections) {
        if (!sectionTable.addOutputShdr(name, shstrtab)) {
            return false;
        }
    }
    // Header for .symtab
    Elf64_Word strtabInd{static_cast<Elf64_Word>(sectionTable.outputShdrs.size() + 1)};
    std::string symtabName{".symtab"};
    sectionTable.outputShdrs[symtabName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_SYMTAB, 0, 0, 0, sizeof(Elf64_Sym) + locSymTable.getSymTabSize() + globSymTable.getSymTabSize(), strtabInd, static_cast<Elf64_Word>(locSymTable.getSymTabSize() + 1), alignof(Elf64_Sym), sizeof(Elf64_Sym)};
    concatVectorString(shstrtab, symtabName);
    // Header for .strtab
    std::string strtabName{".strtab"};
    sectionTable.outputShdrs[strtabName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_STRTAB, 0, 0, 0, locSymTable.getStrTabSize() + globSymTable.getStrTabSize(), 0, 0, 1, 0};
    concatVectorString(shstrtab, strtabName);
    // Header for .shstrtab
    std::string shstrtabName{".shstrtab"};
    sectionTable.outputShdrs[shstrtabName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_STRTAB, 0, 0, 0, shstrtab.size() + 10, 0, 0, 1, 0};
    concatVectorString(shstrtab, shstrtabName);
    return true;
}
//---------------------------------------------------------------------------
void OutputManager::adjustSymbols()
// Adjusts the symbols in the symbol tables after address assignment
{
    locSymTable.adjustSymbols(sectionTable.outputShdrs);
    globSymTable.adjustSymbols(sectionTable.outputShdrs);
}
//---------------------------------------------------------------------------
bool OutputManager::writeOutputFile(const std::string& fileName, std::string& entry)
// Open the output file and write individual components
{
    FDWrapper outFile{fileName, O_CREAT | O_WRONLY, S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH};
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
        if (!sectionTable.writeOutputSection(outFile, name)) {
            return false;
        }
    }
    for (auto& name : sectionTable.textSections) {
        if (!sectionTable.writeOutputSection(outFile, name)) {
            return false;
        }
    }
    for (auto& name : sectionTable.tlsSections) {
        if (!sectionTable.writeOutputSection(outFile, name)) {
            return false;
        }
    }
    for (auto& name : sectionTable.dataSections) {
        if (!sectionTable.writeOutputSection(outFile, name)) {
            return false;
        }
    }

    for (auto& name : sectionTable.noAllocSections) {
        if (!sectionTable.writeOutputSection(outFile, name)) {
            return false;
        }
    }

    if (sectionTable.outputShdrs.contains(".got")) {
        // Write got
        std::cout << "tryna write got" << std::endl;
        lseek(outFile.fd, static_cast<long>(sectionTable.outputShdrs[".got"].sh_offset), SEEK_SET);
        write(outFile.fd, &sectionTable.globOffTable.got[0], sectionTable.globOffTable.got.size());
    }

    // Write symtab
    lseek(outFile.fd, static_cast<long>(sectionTable.outputShdrs[".symtab"].sh_offset), SEEK_SET);
    std::vector<unsigned char> strtab;
    locSymTable.writeSymTab(outFile, strtab);
    globSymTable.writeSymTab(outFile, strtab);

    // Write strtab
    lseek(outFile.fd, static_cast<long>(sectionTable.outputShdrs[".strtab"].sh_offset), SEEK_SET);
    write(outFile.fd, &strtab[0], strtab.size());

    // Write shstrtab
    lseek(outFile.fd, static_cast<long>(sectionTable.outputShdrs[".shstrtab"].sh_offset), SEEK_SET);
    write(outFile.fd, &shstrtab[0], shstrtab.size());

    long shoff{lseek(outFile.fd, 0, SEEK_CUR)};
    if (alignof(Elf64_Shdr) != 0 && shoff % alignof(Elf64_Shdr) != 0) {
        shoff += static_cast<long>(alignof(Elf64_Shdr)) - shoff % alignof(Elf64_Shdr);
        lseek(outFile.fd, shoff, SEEK_SET);
    }

    // Write section headers
    writeShdrs(outFile);

    //TODO join here

    // Write ELF header
    return writeEhdr(outFile, shoff, entry);
}
//---------------------------------------------------------------------------
} // namespace cppld