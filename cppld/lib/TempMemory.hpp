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
    TempMemory() : memory(nullptr), size(0) {}
    //---------------------------------------------------------------------------
    /// Attempts to allocate memory for size many byte, throws an std::runtime_error if this fails
    TempMemory(size_t size);
    //---------------------------------------------------------------------------
    /// Frees up memory
    ~TempMemory();
    //---------------------------------------------------------------------------
    TempMemory(TempMemory&&) noexcept;
    TempMemory& operator=(TempMemory&& other) noexcept;
    //---------------------------------------------------------------------------
    /// A TempMemory cannot be copied
    TempMemory(const TempMemory&) = delete;
    TempMemory& operator=(const TempMemory&) = delete;
    //---------------------------------------------------------------------------
    /// Wraps a call to memcpy with the stored memory as destination
    void copyInto(const void* src, size_t count);
    //---------------------------------------------------------------------------
    /// Wraps access to the memory through the [] operator
    T& operator[](const size_t index);
    //---------------------------------------------------------------------------
    /// Provides raw pointer access to the memory
    const T* getRawAccess();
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
    std::cout << "Making temp :3" << std::endl;
}
//---------------------------------------------------------------------------
template <typename T>
TempMemory<T>::~TempMemory()
// Frees up memory
{
    std::cout << "Freeing temp :3" << std::endl;
    std::free(memory);
}
//---------------------------------------------------------------------------
template <typename T>
TempMemory<T>::TempMemory(TempMemory<T>&& other) noexcept {
    std::cout << "Move making temp :3" << std::endl;

    this->memory = other.memory;
    this->size = other.size;
    other.memory = nullptr;
    other.size = 0;
}
//---------------------------------------------------------------------------
template <typename T>
TempMemory<T>& TempMemory<T>::operator=(TempMemory<T>&& other) noexcept {
    std::cout << "Move assigning temp :3" << std::endl;

    if (this != &other) {
        free(memory);
        this->memory = other.memory;
        this->size = other.size;
        other.memory = nullptr;
        other.size = 0;
    }
    return *this;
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
T& TempMemory<T>::operator[](const size_t index)
// Wraps access to the memory through the [] operator
{
    return memory[index];
}

//---------------------------------------------------------------------------
template <typename T>
const T* TempMemory<T>::getRawAccess()
// Provides raw pointer access to the memory
{
    return memory;
}
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------

#endif