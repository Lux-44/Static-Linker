#include "lib/InputSection.hpp"
#include "lib/Module.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
Elf64_Addr performComputation(int type, Elf64_Addr symVal, Elf64_Addr location, __int128_t addend) {
    switch (type) {
        case R_X86_64_64:
            return symVal + addend;
            break;
        case R_X86_64_PC32:
            return symVal + addend - location;
            break;
        case R_X86_64_PLT32:
            return symVal + addend - location;
            break;
        case R_X86_64_32:
            //truncate to 32 bit????
            return symVal + addend;
            break;
        case R_X86_64_32S:
            //truncate to 32 bit signed????
            return symVal + addend;
            break;
        default:
            //TODO error
            return 0;
            break;
    }
}

void InputSection::writeAndRelocate(FDWrapper& outFile, Elf64_Off shOffset) {
    //What if it wants to relocate a local, how do I know which one
    //The module has its references
    //How do I exactly apply the offset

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
                addend = performComputation(ELF64_R_TYPE(relocations[i].r_info), symVal, shOffset + inSectOffset + offset, addend);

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