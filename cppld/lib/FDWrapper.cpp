#include "lib/FDWrapper.hpp"
#include <iostream>
#include <stdexcept>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
FDWrapper::FDWrapper(const std::string& fileName, int flags, int mode) : fd(open(fileName.c_str(), flags, mode)), size(0)
// Opens the file
{
    // If the file could not be opened
    if (fd < 0) {
        throw std::runtime_error("ERROR: file " + fileName + " could not be oppened");
        return;
    }
    // Create a stat struct
    struct stat sb;
    if (fstat(fd, &sb) == -1) {
        throw std::runtime_error("ERROR: file stats for " + fileName + " could not be acquired");
    }
    size = sb.st_size;
}
//---------------------------------------------------------------------------
FDWrapper::~FDWrapper()
// Closes the file
{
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
off_t FDWrapper::lseekInFile(off_t offset, int whence)
// Wraps a call to lseek
{
    off_t res{lseek(fd, offset, whence)};
    if (-1 == res) {
        throw std::runtime_error("ERROR: lseek returned an error value");
    }
    return res;
}
//---------------------------------------------------------------------------
void FDWrapper::writeInto(const void* buf, off_t offset, size_t count)
// Write from the provided buffer into the file at the provided offset
{
    if (-1 == lseek(fd, offset, SEEK_SET)) {
        throw std::runtime_error("ERROR: lseek returned an error value");
    }
    if (-1 == write(fd, buf, count)) {
        throw std::runtime_error("ERROR: write returned an error value");
    }
}
//---------------------------------------------------------------------------
void FDWrapper::writeInto(const void* buf, size_t count)
// Write from the provided buffer into the file at its current offset
{
    if (-1 == write(fd, buf, count)) {
        throw std::runtime_error("ERROR: write returned an error value");
    }
}
//---------------------------------------------------------------------------
void FDWrapper::writeIntoThreadSafe(const void* buf, off_t offset, size_t count)
// Write from the provided buffer into the file at the provided offset using a mutex
{
    std::unique_lock lock(mutex);
    if (-1 == lseek(fd, offset, SEEK_SET)) {
        throw std::runtime_error("ERROR: lseek returned an error value");
    }
    if (-1 == write(fd, buf, count)) {
        throw std::runtime_error("ERROR: write returned an error value");
    }
}
//---------------------------------------------------------------------------
} // namespace cppld