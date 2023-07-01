#ifndef H_lib_SymbolTable
#define H_lib_SymbolTable
//---------------------------------------------------------------------------
#include <vector>
#include <memory>
#include <string>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// A symbol table that is implemented as a chaining hash table
class SymbolTable {
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    // represents a global symbol
    struct SymbolTableEntry {
        //key is the symbol name
        std::unique_ptr<SymbolTableEntry> next;
        std::string name;
        //unsure
        long value;
        //placeholder
        std::vector<std::string> refs;

    };
    //---------------------------------------------------------------------------
    class iterator {
        //---------------------------------------------------------------------------
        public:
        //---------------------------------------------------------------------------
        using value_type = SymbolTableEntry;
        using difference_type = std::ptrdiff_t;
        using reference = SymbolTableEntry&;
        using pointer = SymbolTableEntry*;
        using iterator_category = std::forward_iterator_tag;
        //---------------------------------------------------------------------------
        private:
        /// The current element
        SymbolTableEntry* current;
        /// A pointer to the bucket that is currently iterated over
        const std::unique_ptr<SymbolTableEntry>* bucket;
        /// A pointer to the first element past the end of the table
        const std::unique_ptr<SymbolTableEntry>* pastEnd;
        //---------------------------------------------------------------------------
        public:
        //---------------------------------------------------------------------------
        /// Default constructor
        iterator() : current(nullptr), bucket(nullptr), pastEnd(nullptr) {}
        //---------------------------------------------------------------------------
        /// Constructor from bucket and pastEnd
        iterator(const std::unique_ptr<SymbolTableEntry>* bucket, const std::unique_ptr<SymbolTableEntry>* end) : current(bucket->get()), bucket(bucket), pastEnd(end) {}
        //---------------------------------------------------------------------------
        /// Constructor from bucket, pastEnd, and current
        iterator(const std::unique_ptr<SymbolTableEntry>* bucket, const std::unique_ptr<SymbolTableEntry>* end, SymbolTableEntry* current) : current(current), bucket(bucket), pastEnd(end) {}
        //---------------------------------------------------------------------------
        /// Copy constructor
        iterator(const iterator& other) = default;
        /// Copy assignment
        iterator& operator=(const iterator&) = default;
        //---------------------------------------------------------------------------
        /// Returns a reference to the entry this iterator points to
        reference operator*() const;
        //---------------------------------------------------------------------------
        /// Returns a pointer to the entry this iterator points to
        pointer operator->() const;
        //---------------------------------------------------------------------------
        /// Increments the iterator
        iterator& operator++();
        //---------------------------------------------------------------------------
        /// Increments the iterator
        iterator operator++(int);
        //---------------------------------------------------------------------------
        /// Returns true if both iterators point to the same element or when both are end iterators
        bool operator==(const iterator&) const;
        //---------------------------------------------------------------------------
        /// Returns false if both iterators point to the same element or when both are end iterators
        bool operator!=(const iterator&) const;
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
private:
/// The hash table, stored as a vector of unique_ptr for easier access
    std::vector<std::unique_ptr<SymbolTableEntry>> chain;
 /// The total number of elements currently stored in the table
    size_t chainSize;
     /// The total number of elements currently stored in the table
    size_t chainSize;
  public:
    //---------------------------------------------------------------------------
    /// Default constructor
    SymbolTable() : chainSize(0) {}
    //---------------------------------------------------------------------------
    /// Destructor
    ~SymbolTable();
    //---------------------------------------------------------------------------
    /// Move constructor
    SymbolTable(SymbolTable&& other) noexcept;
    //---------------------------------------------------------------------------
    /// Move assignment
    SymbolTable& operator=(SymbolTable&& other) noexcept;
    //---------------------------------------------------------------------------
    /// Returns the number of entries in the hash table
    size_t size() const;
    //---------------------------------------------------------------------------
    /// Returns true if the hash table contains an entry with the given key
    bool contains(int64_t key) const;
    //----------------- ----------------------------------------------------------
    /// Searches for an entry with the given key, if it does not exist, creates a new entry
    SymbolTableEntry& operator[](int64_t key);
    //---------------------------------------------------------------------------
    /// Inserts a new entry, if an entry with the same key already exists, overwrites its value
    SymbolTableEntry& insert(int64_t key, SymbolTableEntry&& value);
    //---------------------------------------------------------------------------
    /// Inserts a new entry, if an entry with the same key already exists, overwrites its value
    SymbolTableEntry& insert(SymbolTableEntry entry);
    //---------------------------------------------------------------------------
    /// Removes the entry with the given key if it exists
    void erase(int64_t key);
    //---------------------------------------------------------------------------
    /// Returns an iterator to the first entry in the hash table
    iterator begin();
    //---------------------------------------------------------------------------
    /// Returns the end iterator
    iterator end();
    //---------------------------------------------------------------------------
    /// Returns an iterator that points to the entry with the given key
    iterator find(int64_t key);
    //---------------------------------------------------------------------------

};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif