#ifndef H_lib_FDWrapper
#define H_lib_FDWrapper
//---------------------------------------------------------------------------
#include <mutex>
#include <string>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Wrapper for file descriptor and operations on it
class FDWrapper {
    //---------------------------------------------------------------------------
    /// Needs access to the fd for mmap
    friend class FileMapping;
    //---------------------------------------------------------------------------
    // The managed file descriptor
    int fd;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Stores size of the file
    size_t size;
    //---------------------------------------------------------------------------
    /// Mutex for threadsafe file access
    std::mutex mutex;
    //---------------------------------------------------------------------------
    /// Opens the file
    FDWrapper(const std::string& fileName, int flags, int mode = 0);
    //---------------------------------------------------------------------------
    /// Closes the file
    ~FDWrapper();
    //---------------------------------------------------------------------------
    /// FDWrapper cannot be copied
    FDWrapper(const FDWrapper&) = delete;
    FDWrapper& operator=(const FDWrapper&) = delete;
    //---------------------------------------------------------------------------
    /// FDWrapper can be moved
    FDWrapper(FDWrapper&&) noexcept;
    FDWrapper& operator=(FDWrapper&&) noexcept;
    //---------------------------------------------------------------------------
    /// Wraps a call to lseek
    off_t lseekInFile(off_t offset, int whence);
    //---------------------------------------------------------------------------
    /// Write from the provided buffer into the file at the provided offset
    void writeInto(const void* buf, off_t offset, size_t count);
    //---------------------------------------------------------------------------
    /// Write from the provided buffer into the file at its current offset
    void writeInto(const void* buf, size_t count);
    //---------------------------------------------------------------------------
    /// Write from the provided buffer into the file at the provided offset using a mutex
    void writeIntoThreadSafe(const void* buf, off_t offset, size_t count);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif