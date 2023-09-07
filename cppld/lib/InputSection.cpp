#include "lib/InputSection.hpp"
#include "lib/Module.hpp"
#include <cassert>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace { // Helper functions
//---------------------------------------------------------------------------
Elf64_Addr performComputation(Elf64_Addr symVal, Elf64_Addr location, bool signedAdd, Elf64_Addr addend, uint32_t type)
// Apply the computation indicated by the type of relocation and return the result
{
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
    // Shouldn't be reachable, relocation types are filtered earlier
    assert(false && "ERROR: attempting to compute relocation of unknown or unsupported type");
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
        return;
    }
    if (type == R_X86_64_32 || type == R_X86_64_PC32 || type == R_X86_64_PLT32 || type == R_X86_64_REX_GOTPCRELX || type == R_X86_64_GOTPCRELX || type == R_X86_64_GOTPCREL) {
        uint32_t value{0};
        std::memcpy(&value, &addend, sizeof(uint32_t));
        write(outFile.fd, &value, sizeof(uint32_t));
        return;
    }
    if (type == R_X86_64_32S) {
        /// Initialize with all 1s for sign-extension
        int32_t value{-1};
        std::memcpy(&value, &addend, sizeof(int32_t));
        write(outFile.fd, &value, sizeof(int32_t));
        return;
    }
    // Shouldn't be reachable, relocation types are filtered earlier
    assert(false && "ERROR: attempting to write relocation of unknown or unsupported type");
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
bool InputSection::writeAndRelocate(Elf64_Addr shAddr, FDWrapper& outFile, Elf64_Off outSectOffset, GlobalOffsetTable& globOffTable, Elf64_Off gotOffset)
// Write this input section into the output and perform its relocations
{
    // Set the file offset according to the inout section's internal offset
    lseek(outFile.fd, static_cast<long>(outSectOffset + inSectOffset), SEEK_SET);
    // Access and write the mapped memory through the module
    if (auto modPtr = module.lock()) {
        write(outFile.fd, modPtr->getRawAccess() + sectionHdr.sh_offset, sectionHdr.sh_size);
    } else {
        std::cerr << "ERROR: unable to access memory when writing section " << outSectName << std::endl;
        return false;
    }
    for (size_t i{0}; i < relocations.size(); ++i) {
        // Set initial offset and addend
        // Addend initially is a 64 bit signed value but later in the chain is overwritten with a 64 bit unsigned value
        Elf64_Addr addend;
        // Sign is stored externally
        bool signedAdd{false};
        if (relocations[i].r_addend < 0) {
            addend = static_cast<Elf64_Addr>(relocations[i].r_addend * -1);
            signedAdd = true;
        } else {
            addend = static_cast<Elf64_Addr>(relocations[i].r_addend);
        }

        Elf64_Addr offset{relocations[i].r_offset};

        // Iterate through following relocs
        while (i < relocations.size()) {
            // std::cout << "roffset " << std::hex << relocations[i].r_offset << "  rinfo " << relocations[i].r_info << "  sym  " << ELF64_R_SYM(relocations[i].r_info) << "  type  " << ELF64_R_TYPE(relocations[i].r_info) << std::endl;
            // Concatenate subsequent relocations to same offset
            if (relocations[i].r_offset == offset) {
                // Retrieve symbol value
                Elf64_Addr symVal;
                if (auto modPtr = module.lock()) {
                    symVal = modPtr->symbolRefs[ELF64_R_SYM(relocations[i].r_info)]->definition.st_value;
                } else {
                    std::cerr << "ERROR: unable to access memory when writing section " << outSectName << std::endl;
                    return false;
                }
                if (ELF64_R_TYPE(relocations[i].r_info) == R_X86_64_REX_GOTPCRELX || ELF64_R_TYPE(relocations[i].r_info) == R_X86_64_GOTPCREL || ELF64_R_TYPE(relocations[i].r_info) == R_X86_64_GOTPCRELX) {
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
                //     std::cout << "setting lseek to " << std::hex << static_cast<long>(shOffset + inSectOffset + offset) << std::endl;
                lseek(outFile.fd, static_cast<long>(outSectOffset + inSectOffset + offset), SEEK_SET);
                writeRelocation(ELF64_R_TYPE(relocations[i].r_info), outFile, addend);
                break;
            }
            // If end reached, write
            if (i == relocations.size() - 1) {
                //    std::cout << "rinfo " << std::hex << relocations[i].r_info << std::endl;
                //  std::cout << "setting lseek to " << std::hex << static_cast<long>(shOffset + inSectOffset + offset) << std::endl;
                lseek(outFile.fd, static_cast<long>(outSectOffset + inSectOffset + offset), SEEK_SET);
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