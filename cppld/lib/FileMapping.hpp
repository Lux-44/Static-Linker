#ifndef H_lib_FileMapping
#define H_lib_FileMapping
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Represents a single input file
class FileMapping {
    //---------------------------------------------------------------------------
    /// The mapped memory of the file
    void* map;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// The size of the mapped memory
    size_t mapSize;
    //---------------------------------------------------------------------------
    /// Performs a mapping of the file content and verifies the validity of header attributes, throws an std::runtime_error if this fails
    FileMapping(const FDWrapper& file);
    //---------------------------------------------------------------------------
    /// Unmaps the mapping
    ~FileMapping();
    //---------------------------------------------------------------------------
    /// A FileMapping cannot be moved or copied
    FileMapping(FileMapping&&) noexcept = delete;
    FileMapping& operator=(FileMapping&& other) noexcept = delete;
    FileMapping(const FileMapping&) = delete;
    FileMapping& operator=(const FileMapping&) = delete;
    //---------------------------------------------------------------------------
    /// Provides raw pointer access to the mapped memory
    const char* getRawAccess();
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif