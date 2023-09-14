#include "lib/OutputManager.hpp"
#include <cassert>
#include <iostream>
#include <fcntl.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace { // Helper functions
//---------------------------------------------------------------------------
void concatVectorString(std::vector<unsigned char>& vec, const std::string& str)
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
                                   entryAddr, // entry
                                   sectionTable.pHdrs[0].phdr.p_offset, // phoff
                                   shoff, // shoff
                                   0, // flags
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

    for (size_t i{sectionTable.rOnlySegment.index}; i < sectionTable.rOnlySegment.index + sectionTable.rOnlySegment.size; ++i) {
        sectionTable.addOutputShdr(sectionTable.outSectNames[i], shstrtab);
    }
    for (size_t i{sectionTable.textSegment.index}; i < sectionTable.textSegment.index + sectionTable.textSegment.size; ++i) {
        sectionTable.addOutputShdr(sectionTable.outSectNames[i], shstrtab);
    }
    for (size_t i{sectionTable.tlsSegment.index}; i < sectionTable.tlsSegment.index + sectionTable.tlsSegment.size; ++i) {
        sectionTable.addOutputShdr(sectionTable.outSectNames[i], shstrtab);
    }
    for (size_t i{sectionTable.dataSegment.index}; i < sectionTable.dataSegment.index + sectionTable.dataSegment.size; ++i) {
        sectionTable.addOutputShdr(sectionTable.outSectNames[i], shstrtab);
    }

    // Header for GOT only if at least one relocation requires it
    if (!sectionTable.globOffTable.gotRelIndex.empty()) {
        //  std::cout << "haiii we need a got" << std::endl;
        // Add a symbol that points to the .got
        //   std::string gotSymName{"_GLOBAL_OFFSET_TABLE_"};
        std::cout << sectionTable.globOffTable.got.size() << std::endl;
        Elf64_Sym gotSym{0, ELF64_ST_INFO(STB_LOCAL, STT_OBJECT), STV_DEFAULT, static_cast<Elf64_Half>(sectionTable.outputShdrs.size()), 0, sectionTable.globOffTable.got.size() * sizeof(Elf64_Addr)};
        std::shared_ptr<InputSection> sectPtr;
        locSymTable.addSymbol(sectionTable.gotSymName, gotSym, sectPtr);

        // Add a .got shdr
        //TODO what if there is a got alreadey
        sectionTable.outputShdrs[sectionTable.gotSectName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_PROGBITS, SHF_ALLOC | SHF_WRITE, 0, 0, sectionTable.globOffTable.got.size() * sizeof(Elf64_Addr), 0, 0, alignof(Elf64_Addr), sizeof(Elf64_Addr)};
        concatVectorString(shstrtab, sectionTable.gotSectName);
    }

    /*for (auto& name : sectionTable.noAllocSections) {
        sectionTable.addOutputShdr(name, shstrtab);
    }*/
    for (size_t i{sectionTable.noAllocSegment.index}; i < sectionTable.noAllocSegment.index + sectionTable.noAllocSegment.size; ++i) {
        sectionTable.addOutputShdr(sectionTable.outSectNames[i], shstrtab);
    }
    // Header for .symtab
    Elf64_Word strtabInd{static_cast<Elf64_Word>(sectionTable.outputShdrs.size() + 1)};
    sectionTable.outputShdrs[sectionTable.symtabName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_SYMTAB, 0, 0, 0, sizeof(Elf64_Sym) + locSymTable.getSymTabSize() + globSymTable.getSymTabSize(), strtabInd, static_cast<Elf64_Word>(locSymTable.getNumber() + 1), alignof(Elf64_Sym), sizeof(Elf64_Sym)};
    concatVectorString(shstrtab, sectionTable.symtabName);
    // Header for .strtab
    sectionTable.outputShdrs[sectionTable.strtabName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_STRTAB, 0, 0, 0, locSymTable.getStrTabSize() + globSymTable.getStrTabSize(), 0, 0, 1, 0};
    concatVectorString(shstrtab, sectionTable.strtabName);
    // Header for .shstrtab
    sectionTable.outputShdrs[sectionTable.shstrtabName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_STRTAB, 0, 0, 0, shstrtab.size() + 10, 0, 0, 1, 0};
    concatVectorString(shstrtab, sectionTable.shstrtabName);
    return true;
}
//---------------------------------------------------------------------------
void OutputManager::adjustSymbols()
// Adjusts the symbols in the symbol tables after address assignment
{
    locSymTable.adjustSymbols(sectionTable.gotSectName, sectionTable.outputShdrs, sectionTable.gotSymName);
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

    std::vector<std::thread> threadPool;
    // Write sections
    for (size_t i{sectionTable.rOnlySegment.index}; i < sectionTable.rOnlySegment.index + sectionTable.rOnlySegment.size; ++i) {
        sectionTable.writeOutputSection(outFile, threadPool, sectionTable.outSectNames[i]);
    }
    for (size_t i{sectionTable.textSegment.index}; i < sectionTable.textSegment.index + sectionTable.textSegment.size; ++i) {
        sectionTable.writeOutputSection(outFile, threadPool, sectionTable.outSectNames[i]);
    }
    for (size_t i{sectionTable.tlsSegment.index}; i < sectionTable.tlsSegment.index + sectionTable.tlsSegment.size; ++i) {
        sectionTable.writeOutputSection(outFile, threadPool, sectionTable.outSectNames[i]);
    }
    for (size_t i{sectionTable.dataSegment.index}; i < sectionTable.dataSegment.index + sectionTable.dataSegment.size; ++i) {
        sectionTable.writeOutputSection(outFile, threadPool, sectionTable.outSectNames[i]);
    }
    for (size_t i{sectionTable.noAllocSegment.index}; i < sectionTable.noAllocSegment.index + sectionTable.noAllocSegment.size; ++i) {
        sectionTable.writeOutputSection(outFile, threadPool, sectionTable.outSectNames[i]);
    }

    // Join threads here
    for (auto& t : threadPool) {
        t.join();
    }

    // Write got last
    if (sectionTable.outputShdrs.contains(sectionTable.gotSectName)) {
        // Write got
        lseek(outFile.fd, static_cast<long>(sectionTable.outputShdrs[sectionTable.gotSectName].sh_offset), SEEK_SET);
        write(outFile.fd, &sectionTable.globOffTable.got[0], sectionTable.globOffTable.got.size() * sizeof(Elf64_Addr));
    }

    // Write symtab
    lseek(outFile.fd, static_cast<long>(sectionTable.outputShdrs[sectionTable.symtabName].sh_offset), SEEK_SET);
    std::vector<unsigned char> strtab;
    locSymTable.writeSymTab(outFile, strtab);
    globSymTable.writeSymTab(outFile, strtab);

    // Write strtab
    lseek(outFile.fd, static_cast<long>(sectionTable.outputShdrs[sectionTable.strtabName].sh_offset), SEEK_SET);
    write(outFile.fd, &strtab[0], strtab.size());

    // Write shstrtab
    lseek(outFile.fd, static_cast<long>(sectionTable.outputShdrs[sectionTable.shstrtabName].sh_offset), SEEK_SET);
    write(outFile.fd, &shstrtab[0], shstrtab.size());

    long shoff{lseek(outFile.fd, 0, SEEK_CUR)};
    if (alignof(Elf64_Shdr) != 0 && shoff % alignof(Elf64_Shdr) != 0) {
        shoff += static_cast<long>(alignof(Elf64_Shdr) - shoff % alignof(Elf64_Shdr));
        lseek(outFile.fd, shoff, SEEK_SET);
    }

    // Write section headers
    sectionTable.writeShdrs(outFile);

    // Write ELF header
    return writeEhdr(outFile, shoff, entry);
}
//---------------------------------------------------------------------------
} // namespace cppld