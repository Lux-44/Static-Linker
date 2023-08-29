#include "lib/InputSection.hpp"
#include "lib/Module.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
void InputSection::writeAndRelocate(FDWrapper& outFile) {
    // Access the mapped memory through the module
    write(outFile.fd, static_cast<unsigned char*>(module.lock()->map) + sectionHdr.sh_offset, sectionHdr.sh_size);
    /*for (auto& reloc : relocations) {
        //TODO apply relocations
    }*/
}
//---------------------------------------------------------------------------
} // namespace cppld