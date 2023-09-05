#include "lib/InputSection.hpp"
#include "lib/Module.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace { // Helper functions
//---------------------------------------------------------------------------
Elf64_Addr performComputation(Elf64_Addr symVal, Elf64_Addr location, bool signedAdd, Elf64_Addr addend, uint32_t type)
// Apply the computation indicated by the type of relocation and return the result
{
    std::cout << "comping reloc " << std::hex << symVal << " " << addend << " " << location << std::endl;
    // Truncation according to type happens later
    if (type == R_X86_64_64 || type == R_X86_64_32 || type == R_X86_64_32S) {
        if (signedAdd) {
            return symVal - addend;
        }
        return symVal + addend;
    }
    if (type == R_X86_64_PC32 || type == R_X86_64_PLT32) {
        if (signedAdd) {
            return symVal - addend - location;
        }
        return symVal + addend - location;
    }
    // Shouldn't be reachable, TODO error
    return 0;
}
//---------------------------------------------------------------------------
Elf64_Addr performGotComputation(Elf64_Addr location, bool signedAdd, Elf64_Addr addend, size_t gotInd, Elf64_Off gotOffset)
// Apply the computation for a GOT relocation
{
    if (signedAdd) {
        return gotInd + gotOffset - addend - location;
    }
    return gotInd + gotOffset + addend - location;
}
//---------------------------------------------------------------------------
void writeRelocation(uint32_t type, FDWrapper& outFile, Elf64_Addr addend)
// Truncate and reinterpret the value according to type of last relocation of the chain
{
    if (type == R_X86_64_64) {
        write(outFile.fd, &addend, sizeof(Elf64_Addr));
    }
    if (type == R_X86_64_32 || type == R_X86_64_PC32 || type == R_X86_64_PLT32 || type == R_X86_64_REX_GOTPCRELX || type == R_X86_64_GOTPCRELX || type == R_X86_64_GOTPCREL) {
        uint32_t value{0};
        std::memcpy(&value, &addend, sizeof(uint32_t));
        std::cout << "writing reloc " << std::hex << value << std::endl;
        //TODO this seems to be wrong for PLT
        write(outFile.fd, &value, sizeof(uint32_t));
    }
    if (type == R_X86_64_32S) {
        /// Initialize with all 1s for sign-extension
        int32_t value{-1};

        std::memcpy(&value, &addend, sizeof(int32_t));

        write(outFile.fd, &value, sizeof(int32_t));
    }
}
//---------------------------------------------------------------------------
bool compRelas(Elf64_Rela& rela, Elf64_Rela& relb)
// Returns true iff the rela entries are equal
{
    return rela.r_addend == relb.r_addend && rela.r_info == relb.r_info && rela.r_offset == relb.r_offset;
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
bool InputSection::writeAndRelocate(Elf64_Addr shAddr, FDWrapper& outFile, Elf64_Off shOffset, GlobalOffsetTable& globOffTable, Elf64_Off gotOffset)
// Write this input section into the output and perform its relocations
{
    if (module.expired()) {
        std::cerr << "ERROR: unable to access memory of input file when writing output section " << outSectName << std::endl;
        return false;
    }
    // Set the file offset according to the inout section's internal offset
    lseek(outFile.fd, static_cast<long>(shOffset + inSectOffset), SEEK_SET);
    // Access the mapped memory through the module
    write(outFile.fd, module.lock()->getRawAccess() + sectionHdr.sh_offset, sectionHdr.sh_size);
    for (size_t i{0}; i < relocations.size(); ++i) {
        // Set initial offset and addend
        // Addend initially is a 64 signed value but later in the chain is overwritten with a 64 unsigned value
        Elf64_Addr addend;
        bool signedAdd{false};
        if (relocations[i].r_addend < 0) {
            addend = static_cast<Elf64_Addr>(relocations[i].r_addend * -1);
            signedAdd = true;
        } else {
            addend = static_cast<Elf64_Addr>(relocations[i].r_addend);
        }

        Elf64_Addr offset{relocations[i].r_offset};
        std::cout << "roffset " << std::hex << relocations[i].r_offset << std::endl;

        // Iterate through following relocs
        while (i < relocations.size()) {
            // Concatenate relocations to same offset
            if (relocations[i].r_offset == offset) {
                std::string& symName{module.lock()->symbolNames[ELF64_R_SYM(relocations[i].r_info)]};
                Elf64_Addr symVal{module.lock()->symbolRefs[symName]->definition.st_value};

                if (ELF64_R_TYPE(relocations[i].r_info) == R_X86_64_REX_GOTPCRELX || ELF64_R_TYPE(relocations[i].r_info) == R_X86_64_GOTPCRELX) {
                    // Perform computation for GOT relocations
                    size_t gotInd{0};
                    for (auto& it : globOffTable.gotIndex) {
                        if (compRelas(relocations[i], it.second)) {
                            gotInd = it.first;
                        }
                    }
                    addend = performGotComputation(shAddr + inSectOffset + offset, signedAdd, addend, gotInd, gotOffset);
                    signedAdd = false;
                    // Write adress of symbol into the global offset table
                    globOffTable.got[gotInd] = symVal;
                } else {
                    // Perform computation
                    addend = performComputation(symVal, shAddr + inSectOffset + offset, signedAdd, addend, ELF64_R_TYPE(relocations[i].r_info));
                    signedAdd = false;
                }
            } else {
                // Different offset, needs to be applied by itself
                --i;
                // Go back to last relocation of chain and write the relocation
                std::cout << "setting lseek to " << std::hex << static_cast<long>(shOffset + inSectOffset + offset) << std::endl;
                lseek(outFile.fd, static_cast<long>(shOffset + inSectOffset + offset), SEEK_SET);
                writeRelocation(ELF64_R_TYPE(relocations[i].r_info), outFile, addend);
                break;
            }
            // If end reached, write
            if (i == relocations.size() - 1) {
                std::cout << "rinfo " << std::hex << relocations[i].r_info << std::endl;

                std::cout << "setting lseek to " << std::hex << static_cast<long>(shOffset + inSectOffset + offset) << std::endl;
                lseek(outFile.fd, static_cast<long>(shOffset + inSectOffset + offset), SEEK_SET);
                writeRelocation(ELF64_R_TYPE(relocations[i].r_info), outFile, addend);
                break;
            } else {
                ++i;
            }
        }
    }
    return true;
}
//---------------------------------------------------------------------------
} // namespace cppld