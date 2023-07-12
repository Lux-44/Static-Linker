#include "lib/ELFReader.hpp"

namespace cppld {

//---------------------------------------------------------------------------
/// Namespace for helper functions
//---------------------------------------------------------------------------
namespace {
bool isELFHeader(const std::array<unsigned char, 8>& ident) {
    std::array<unsigned char, 4> magic{0x7f, 0x45, 0x4c, 0x46};
    for (size_t i{0}; i < 4; ++i) {
        if (ident[i] != magic[i]) {
            return false;
        }
    }
    return true;
}
bool isArchiveHeader(const std::array<unsigned char, 8>& ident) {
    std::array<unsigned char, 8> magic{'!', '<', 'a', 'r', 'c', 'h', '>', '\n'};
    for (size_t i{0}; i < 8; ++i) {
        if (ident[i] != magic[i]) {
            return false;
        }
    }
    return true;
}

} // namespace
//---------------------------------------------------------------------------
/// Implementation of File
//---------------------------------------------------------------------------
ELFReader::File::File(const std::string& fileName) : fd(open(fileName.c_str(), O_RDONLY)) {
    if (fd < 0) {
        //TODO set errno
        std::cerr << "file could not be oppened" << std::endl;
    }

    //create a stat struct
    if (fstat(fd, &sb) == -1) {
        //TODO errno
        std::cerr << "stats" << std::endl;
    }
}
//---------------------------------------------------------------------------
ELFReader::File::~File() {
    if (fd >= 0) {
        close(fd);
    }
}
//---------------------------------------------------------------------------
ELFReader::File::File(File&& other) noexcept
/// Move constructor
{
    if (fd != other.fd) {
        fd = other.fd;
        other.fd = -1;
    }
}
//---------------------------------------------------------------------------
ELFReader::File& ELFReader::File::operator=(File&& other) noexcept
/// Move assignment
{
    if (fd != other.fd) {
        fd = other.fd;
        other.fd = -1;
    }
    return *this;
}
//---------------------------------------------------------------------------
/// Implementation of ELFReader
//---------------------------------------------------------------------------
void ELFReader::lookupFile(const std::string& fileName) {
    //open file
    File file{fileName};
    //TODO look errno

    if (file.sb.st_size < 8) {
        //TODO errno
        std::cerr << "file too small" << std::endl;
        return;
    }
    //look at the first 8 bytes if archive or elf
    std::array<unsigned char, 8> ident;
    if (read(file.fd, &ident, 8) == -1) {
        //TODO errno
        std::cerr << "error in read" << std::endl;
    }
    std::cout << isELFHeader(ident) << isArchiveHeader(ident)
              << std::endl;
}
//---------------------------------------------------------------------------

}; // namespace cppld

/*
int main(int argc, const char* argv[]) {
    cppld::ELFReader read;
    read.lookupFile(std::string{argv[1]});
    return 0;
}
*/