#ifndef H_lib_TempMemory
#define H_lib_TempMemory
//---------------------------------------------------------------------------
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <iostream>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// RAII wrapper for memory of type T that is only temporarily used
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
    // TempMemory() : size(0) {}
    //---------------------------------------------------------------------------
    /// size is in byte
    TempMemory(size_t size);
    //---------------------------------------------------------------------------
    ~TempMemory();
    //---------------------------------------------------------------------------
    /// Wraps a call to memcpy with the stored memory as destination
    void memCopy(const void* src, size_t count);
    //---------------------------------------------------------------------------
    T& operator[](const size_t index) { return memory[index]; }
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
template <typename T>
TempMemory<T>::TempMemory(size_t size) : memory{reinterpret_cast<T*>(std::malloc(size))}, size(size) {
    if (memory == nullptr) {
        //TODO here be error
        std::cerr << "ERROR: memory allocation failed" << std::endl;
        errno = ENOMEM;
    }
}
//---------------------------------------------------------------------------
template <typename T>
TempMemory<T>::~TempMemory() {
    free(memory);
}
//---------------------------------------------------------------------------
template <typename T>
void TempMemory<T>::memCopy(const void* src, size_t count) {
    std::memcpy(memory, src, count);
}
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------

#endif