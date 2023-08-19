#include "lib/FDWrapper.hpp"
#include <iostream>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
FDWrapper::FDWrapper(const std::string& fileName) : fd(open(fileName.c_str(), O_RDONLY)), size(0) {
    if (fd < 0) {
        // errno set by open
        std::cerr << "ERROR: file could not be oppened" << std::endl;
        return;
    }
    // create a stat struct
    struct stat sb;
    if (fstat(fd, &sb) == -1) {
        // errno set by fstat
        std::cerr << "ERROR: file stats could not be acquired" << std::endl;
    }
    size = sb.st_size;
}
//---------------------------------------------------------------------------
FDWrapper::~FDWrapper() {
    if (fd >= 0) {
        close(fd);
    }
}
//---------------------------------------------------------------------------
FDWrapper::FDWrapper(FDWrapper&& other) noexcept
/// Move constructor
{
    if (fd != other.fd) {
        fd = other.fd;
        other.fd = -1;
    }
}
//---------------------------------------------------------------------------
FDWrapper& FDWrapper::operator=(FDWrapper&& other) noexcept
/// Move assignment
{
    if (fd != other.fd) {
        fd = other.fd;
        other.fd = -1;
    }
    return *this;
}
//---------------------------------------------------------------------------
} // namespace cppld