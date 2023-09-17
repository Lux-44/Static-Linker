#include "lib/OutputManager.hpp"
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
uint64_t getAlignIncr(uint64_t addr, uint64_t align)
// Returns the increase needed to align addr with align
{
    if (align != 0 && addr % align != 0) {
        return align - (addr % align);
    }
    return 0;
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
void OutputManager::writeEhdr(FDWrapper& outFile, size_t shoff, std::string& entry)
// Generates and writes the ELF header of the file
{
    Elf64_Addr entryAddr{globSymTable.getEntryAddr(entry)};
    if (entryAddr == 0) {
        std::cerr << "WARNING: could not find entry symbol " << entry << ", default value is used and executable will likely not be functional" << std::endl;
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
    outFile.writeInto(&outHdr, 0, sizeof(Elf64_Ehdr));
}
//---------------------------------------------------------------------------
void OutputManager::generateShdrs()
// Generates the output section headers, requires information from the symbol tables
{
    // Generate shdrs in order
    shstrtab.push_back('\0');
    sectionTable.outputShdrs[""] = Elf64_Shdr{0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0};

    for (size_t i{sectionTable.rOnlySegment.nameIndex}; i < sectionTable.rOnlySegment.nameIndex + sectionTable.rOnlySegment.nameCount; ++i) {
        sectionTable.addOutputShdr(sectionTable.outSectNames[i], shstrtab);
    }
    for (size_t i{sectionTable.textSegment.nameIndex}; i < sectionTable.textSegment.nameIndex + sectionTable.textSegment.nameCount; ++i) {
        sectionTable.addOutputShdr(sectionTable.outSectNames[i], shstrtab);
    }
    for (size_t i{sectionTable.tlsSegment.nameIndex}; i < sectionTable.tlsSegment.nameIndex + sectionTable.tlsSegment.nameCount; ++i) {
        sectionTable.addOutputShdr(sectionTable.outSectNames[i], shstrtab);
    }
    // Header for GOT only if at least one relocation requires it
    if (sectionTable.gotSegment.nameCount != 0) {
        // Add a symbol that points to the .got
        Elf64_Sym gotSym{0, ELF64_ST_INFO(STB_LOCAL, STT_OBJECT), STV_DEFAULT, static_cast<Elf64_Half>(sectionTable.outputShdrs.size()), 0, sectionTable.globOffTable.got.size() * sizeof(Elf64_Addr)};
        std::shared_ptr<InputSection> sectPtr;
        locSymTable.addSymbol(sectionTable.gotSymName, gotSym, sectPtr);
        // Add a .got shdr
        sectionTable.outputShdrs[sectionTable.gotSectName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_PROGBITS, SHF_ALLOC | SHF_WRITE, 0, 0, sectionTable.globOffTable.got.size() * sizeof(Elf64_Addr), 0, 0, alignof(Elf64_Addr), sizeof(Elf64_Addr)};
        concatVectorString(shstrtab, sectionTable.outSectNames[sectionTable.gotSegment.nameIndex]);
    }
    for (size_t i{sectionTable.dataSegment.nameIndex}; i < sectionTable.dataSegment.nameIndex + sectionTable.dataSegment.nameCount; ++i) {
        sectionTable.addOutputShdr(sectionTable.outSectNames[i], shstrtab);
    }
    for (size_t i{sectionTable.noAllocSegment.nameIndex}; i < sectionTable.noAllocSegment.nameIndex + sectionTable.noAllocSegment.nameCount; ++i) {
        sectionTable.addOutputShdr(sectionTable.outSectNames[i], shstrtab);
    }
    // Header for .symtab
    Elf64_Word strtabInd{static_cast<Elf64_Word>(sectionTable.outputShdrs.size() + 1)};
    sectionTable.outputShdrs[sectionTable.symtabName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_SYMTAB, 0, 0, 0, sizeof(Elf64_Sym) + locSymTable.getSymTabSize() + globSymTable.getSymTabSize(), strtabInd, static_cast<Elf64_Word>(locSymTable.getSymTabCount() + 1), alignof(Elf64_Sym), sizeof(Elf64_Sym)};
    concatVectorString(shstrtab, sectionTable.symtabName);
    // Header for .strtab
    sectionTable.outputShdrs[sectionTable.strtabName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_STRTAB, 0, 0, 0, locSymTable.getStrTabSize() + globSymTable.getStrTabSize(), 0, 0, 1, 0};
    concatVectorString(shstrtab, sectionTable.strtabName);
    // Header for .shstrtab
    sectionTable.outputShdrs[sectionTable.shstrtabName] = Elf64_Shdr{static_cast<Elf64_Word>(shstrtab.size()), SHT_STRTAB, 0, 0, 0, shstrtab.size() + 10, 0, 0, 1, 0};
    concatVectorString(shstrtab, sectionTable.shstrtabName);
}
//---------------------------------------------------------------------------
void OutputManager::adjustSymbols()
// Adjusts the symbols in the symbol tables after address assignment
{
    locSymTable.adjustSymbols(sectionTable.gotSectName, sectionTable.outputShdrs, sectionTable.gotSymName);
    globSymTable.adjustSymbols(sectionTable.outputShdrs);
}
//---------------------------------------------------------------------------
void OutputManager::writeOutputFile(const std::string& fileName, std::string& entry)
// Open the output file and write individual components
{
    FDWrapper outFile{fileName, O_CREAT | O_WRONLY, S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH};
    // ELF header is written last
    //   lseek(outFile.fd, sizeof(Elf64_Ehdr), SEEK_SET);
    outFile.lseekInFile(sizeof(Elf64_Ehdr), SEEK_SET);

    // Write phdrs
    for (auto& outSeg : sectionTable.pHdrs) {
        if (outSeg.phdr.p_type != PT_NULL) {
            outFile.writeInto(&outSeg.phdr, sizeof(Elf64_Phdr));
        }
    }

    std::vector<std::thread> threadPool;
    // Write sections parallelized
    for (size_t i{sectionTable.rOnlySegment.nameIndex}; i < sectionTable.rOnlySegment.nameIndex + sectionTable.rOnlySegment.nameCount; ++i) {
        sectionTable.writeOutputSection(outFile, threadPool, sectionTable.outSectNames[i]);
    }
    for (size_t i{sectionTable.textSegment.nameIndex}; i < sectionTable.textSegment.nameIndex + sectionTable.textSegment.nameCount; ++i) {
        sectionTable.writeOutputSection(outFile, threadPool, sectionTable.outSectNames[i]);
    }
    for (size_t i{sectionTable.tlsSegment.nameIndex}; i < sectionTable.tlsSegment.nameIndex + sectionTable.tlsSegment.nameCount; ++i) {
        sectionTable.writeOutputSection(outFile, threadPool, sectionTable.outSectNames[i]);
    }
    for (size_t i{sectionTable.dataSegment.nameIndex}; i < sectionTable.dataSegment.nameIndex + sectionTable.dataSegment.nameCount; ++i) {
        sectionTable.writeOutputSection(outFile, threadPool, sectionTable.outSectNames[i]);
    }
    for (size_t i{sectionTable.noAllocSegment.nameIndex}; i < sectionTable.noAllocSegment.nameIndex + sectionTable.noAllocSegment.nameCount; ++i) {
        sectionTable.writeOutputSection(outFile, threadPool, sectionTable.outSectNames[i]);
    }

    // Join threads here
    for (auto& t : threadPool) {
        t.join();
    }

    // Write got
    if (sectionTable.outputShdrs.contains(sectionTable.gotSectName)) {
        outFile.writeInto(&sectionTable.globOffTable.got[0], static_cast<off_t>(sectionTable.outputShdrs[sectionTable.gotSectName].sh_offset), sectionTable.globOffTable.got.size() * sizeof(Elf64_Addr));
    }
    // Write symtab
    outFile.lseekInFile(static_cast<off_t>(sectionTable.outputShdrs[sectionTable.symtabName].sh_offset), SEEK_SET);
    std::vector<unsigned char> strtab;
    locSymTable.writeSymTab(outFile, strtab);
    globSymTable.writeSymTab(outFile, strtab);
    // Write strtab
    outFile.writeInto(&strtab[0], static_cast<off_t>(sectionTable.outputShdrs[sectionTable.strtabName].sh_offset), strtab.size());
    // Write shstrtab
    outFile.writeInto(&shstrtab[0], static_cast<off_t>(sectionTable.outputShdrs[sectionTable.shstrtabName].sh_offset), shstrtab.size());
    // Obtain the shoff
    off_t shoff{outFile.lseekInFile(0, SEEK_CUR)};
    auto incr{getAlignIncr(shoff, alignof(Elf64_Shdr))};
    if (incr != 0) {
        shoff += static_cast<off_t>(incr);
        outFile.lseekInFile(shoff, SEEK_SET);
    }
    // Write section headers
    sectionTable.writeShdrs(outFile);
    // Write ELF header
    writeEhdr(outFile, shoff, entry);
}
//---------------------------------------------------------------------------
} // namespace cppld