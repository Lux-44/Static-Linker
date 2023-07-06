#ifndef H_lib_InputFile
#define H_lib_InputFile
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
namespace cppld {
/// Represents a single input file
struct InputFile {
    enum FileType {
        Object,
        SharedObject,
        Archive
    };
    const FileType fileType;
};
} // namespace cppld
//---------------------------------------------------------------------------
#endif