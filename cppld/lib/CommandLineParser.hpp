#ifndef H_lib_CommandLine
#define H_lib_CommandLine
//---------------------------------------------------------------------------
#include <array>
#include <functional>
#include <stack>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// Parses the command line arguments
class CommandLineParser {
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Stores information related to an input file
    struct FileSpecs {
        //---------------------------------------------------------------------------
        std::string name;
        //---------------------------------------------------------------------------
        /// If dynamic linking is enabled for this file (in case it is a library)
        int dynamicEnabled;
        //---------------------------------------------------------------------------
        /// If this file has been provided via the -l option
        bool pathSearch;
        //---------------------------------------------------------------------------        //---------------------------------------------------------------------------
        // bool operator==(const FileSpecs& other) const { return libName == other.libName && dynamicEnabled == other.dynamicEnabled; }
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    /// Represents the effects of the command line args
    struct Settings {
        //---------------------------------------------------------------------------
        /// The name of the output file
        std::string outputFile{"a.out"};
        //---------------------------------------------------------------------------
        /// The entry symbol
        std::string entrySymbol{"_start"};
        //---------------------------------------------------------------------------
        /// 1 if linking against shared libraries is enabled
        int dynamicEnabled{1};
        //---------------------------------------------------------------------------
        std::stack<int> dynStack;
        //---------------------------------------------------------------------------
        /// Stores  all passed files, both libraries and objects
        std::vector<FileSpecs> inputFiles;
        //---------------------------------------------------------------------------
        /// Stores the library search path
        std::vector<std::string> searchDirs;
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    /// Parses the command line arguments
    Settings static parseArguments(int argc, char** argv);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif