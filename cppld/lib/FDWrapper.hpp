#ifndef H_lib_FDWrapper
#define H_lib_FDWrapper
//---------------------------------------------------------------------------
#include <mutex>
#include <string>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// RAII wrapper for file descriptor that opens the file in read only mode
class FDWrapper {
    //---------------------------------------------------------------------------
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
    std::mutex mutex;
    //---------------------------------------------------------------------------
    FDWrapper(const std::string& fileName, int flags, int mode = 0);
    //---------------------------------------------------------------------------
    ~FDWrapper();
    //---------------------------------------------------------------------------
    /// File cannot be copied
    FDWrapper(const FDWrapper&) = delete;
    /// File cannot be copied
    FDWrapper& operator=(const FDWrapper&) = delete;
    //---------------------------------------------------------------------------
    /// Move constructor
    FDWrapper(FDWrapper&&) noexcept;
    /// Move assignment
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