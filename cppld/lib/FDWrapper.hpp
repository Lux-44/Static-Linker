#ifndef H_lib_FDWrapper
#define H_lib_FDWrapper
//---------------------------------------------------------------------------
#include <mutex>
#include <string>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// RAII wrapper for file descriptor that opens the file in read only mode
struct FDWrapper {
    //---------------------------------------------------------------------------
    int fd = -1;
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
    void writeThreadSafe(const void* buf, off_t offset, size_t count);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif