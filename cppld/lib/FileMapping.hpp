#ifndef H_lib_FileMapping
#define H_lib_FileMapping
//---------------------------------------------------------------------------
#include "lib/FDWrapper.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
class FileMapping {
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// The mapped memory of the file
    void* map;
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
    bool isValidELF();
    //---------------------------------------------------------------------------
    bool isArchive();
    //---------------------------------------------------------------------------
    /// A FileMapping cannot be moved or copied
    FileMapping(FileMapping&&) noexcept = delete;
    FileMapping& operator=(FileMapping&& other) noexcept = delete;
    FileMapping(const FileMapping&) = delete;
    FileMapping& operator=(const FileMapping&) = delete;
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif