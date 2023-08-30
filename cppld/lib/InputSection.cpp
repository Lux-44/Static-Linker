#include "lib/InputSection.hpp"
#include "lib/Module.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
Elf64_Addr performComputation(Elf64_Addr symVal, Elf64_Addr location, __int128_t addend, int type) {
    // Truncation according to type happens later
    if (type == R_X86_64_64 || type == R_X86_64_32 || type == R_X86_64_32S) {
        return symVal + addend;
    }
    if (type == R_X86_64_PC32 || type == R_X86_64_PLT32) {
        return symVal + addend - location;
    }
    // Shouldn't be reachable, TODO error
    return 0;
}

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
        // addend is __int128 because it initially is a 64 signed value but later in the chain is overwritten with a 64 unsigned value
        __int128_t addend{relocations[i].r_addend};
        Elf64_Addr offset{relocations[i].r_offset};

        // Iterate through following relocs
        while (i < relocations.size()) {
            // Concatenate if same offset
            if (relocations[i].r_offset == offset) {
                std::string& symName{module.lock()->symbolNames[ELF64_R_SYM(relocations[i].r_info)]};
                Elf64_Addr symVal{module.lock()->symbolRefs[symName]->definition.st_value};

                // Perform computation
                addend = performComputation(symVal, shOffset + inSectOffset + offset, addend, ELF64_R_TYPE(relocations[i].r_info));

            } else {
                // Different offset, needs to be applied by itself
                // Go back to last relocation of chain and break
                --i;
                break;
            }
            ++i;
        }

        // TODO truncate value according to type of last relocation of the chain

        // Write
        lseek(outFile.fd, shOffset + inSectOffset + offset, SEEK_SET);
        // write(outFile.fd, , sectionHdr.sh_size);
    }
}
//---------------------------------------------------------------------------
} // namespace cppld