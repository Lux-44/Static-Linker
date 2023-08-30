#include "lib/InputSection.hpp"
#include "lib/Module.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
namespace {
//---------------------------------------------------------------------------
Elf64_Addr performComputation(Elf64_Addr symVal, Elf64_Addr location, bool signedAdd, Elf64_Addr addend, int type) {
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
    //---------------------------------------------------------------------------
}
//---------------------------------------------------------------------------
void writeRelocation(int type, FDWrapper& outFile, Elf64_Addr addend) {
    if (type == R_X86_64_64) {
        write(outFile.fd, &addend, sizeof(Elf64_Addr));
    }
    if (type == R_X86_64_32 || type == R_X86_64_PC32 || type == R_X86_64_PLT32) {
        uint32_t value{0};
        std::memcpy(&value, &addend, sizeof(uint32_t));
        write(outFile.fd, &value, 4);
    }
    if (type == R_X86_64_32S) {
        /// Initialize with all 1s for sign-extension
        int32_t value{-1};
        std::memcpy(&value, &addend, sizeof(int32_t));
        write(outFile.fd, &value, 4);
    }
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
void InputSection::writeAndRelocate(FDWrapper& outFile, Elf64_Off shOffset) {
    if (module.expired()) {
        //TODO error
    }
    // Set the file offset according to the inout section's internal offset
    lseek(outFile.fd, shOffset + inSectOffset, SEEK_SET);
    // Access the mapped memory through the module
    write(outFile.fd, static_cast<unsigned char*>(module.lock()->map) + sectionHdr.sh_offset, sectionHdr.sh_size);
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

        // Iterate through following relocs
        while (i < relocations.size()) {
            // Concatenate relocations to same offset
            if (relocations[i].r_offset == offset) {
                std::string& symName{module.lock()->symbolNames[ELF64_R_SYM(relocations[i].r_info)]};
                Elf64_Addr symVal{module.lock()->symbolRefs[symName]->definition.st_value};
                // Perform computation
                addend = performComputation(symVal, shOffset + inSectOffset + offset, signedAdd, addend, ELF64_R_TYPE(relocations[i].r_info));

            } else {
                // Different offset, needs to be applied by itself
                // Go back to last relocation of chain and write the relocation
                --i;
                lseek(outFile.fd, shOffset + inSectOffset + offset, SEEK_SET);
                writeRelocation(ELF64_R_TYPE(relocations[i].r_info), outFile, addend);
                break;
            }
            ++i;
        }

        // Truncate and reinterpret the value according to type of last relocation of the chain
    }
}
//---------------------------------------------------------------------------
} // namespace cppld