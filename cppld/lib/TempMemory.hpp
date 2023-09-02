#ifndef H_lib_TempMemory
#define H_lib_TempMemory
//---------------------------------------------------------------------------
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <type_traits>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Wrapper for memory of type T
//---------------------------------------------------------------------------
template <typename T>
class TempMemory {
    //---------------------------------------------------------------------------
    T* memory;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    size_t size;
    //---------------------------------------------------------------------------
    TempMemory() : size(0) {}
    //---------------------------------------------------------------------------
    /// Attempts to allocate memory for size many byte, throws an std::runtime_error if this fails
    TempMemory(size_t size);
    //---------------------------------------------------------------------------
    /// Frees up memory
    ~TempMemory();
    //---------------------------------------------------------------------------
    /// A TempMemory cannot be moved or copied
    TempMemory(TempMemory&&) noexcept = delete;
    TempMemory& operator=(TempMemory&& other) noexcept = delete;
    TempMemory(const TempMemory&) = delete;
    TempMemory& operator=(const TempMemory&) = delete;
    //---------------------------------------------------------------------------
    /// Wraps a call to memcpy with the stored memory as destination
    void copyInto(const void* src, size_t count);
    //---------------------------------------------------------------------------
    T& operator[](const size_t index);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
template <typename T>
TempMemory<T>::TempMemory(size_t size) : memory{reinterpret_cast<T*>(std::malloc(size))}, size(size)
// Attempts to allocate memory for size many byte, throws an std::runtime_error if this fails
{
    if (memory == nullptr) {
        throw std::runtime_error("ERROR: memory allocation failed");
    }
}
//---------------------------------------------------------------------------
template <typename T>
TempMemory<T>::~TempMemory()
// Frees up memory
{
    std::free(memory);
}
//---------------------------------------------------------------------------
template <typename T>
void TempMemory<T>::copyInto(const void* src, size_t count)
// Wraps a call to memcpy with the stored memory as destination
{
    std::memcpy(memory, src, count);
}
//---------------------------------------------------------------------------
template <typename T>
T& TempMemory<T>::operator[](const size_t index) {
    return memory[index];
}
//---------------------------------------------------------------------------
/*template <typename T, typename = std::enable_if_t<std::is_void<T>::value>>
T& TempMemory<T>::operator[](const size_t index) {
    return memory[index];
}*/
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------

#endif