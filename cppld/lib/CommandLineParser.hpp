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
    /// Stores both the name of the library as well as if dynamic linking is enabled for it
    struct LibSpecs {
        //---------------------------------------------------------------------------
        std::string libName;
        bool dynamicEnabled{true};
        LibSpecs(std::string&& libName, bool dynamicEnabled) : libName(libName), dynamicEnabled(dynamicEnabled) {}
        bool operator==(const LibSpecs& other) const { return libName == other.libName && dynamicEnabled == other.dynamicEnabled; }
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    /// Represents the effects of the command line args
    struct Settings {
        //---------------------------------------------------------------------------
        /// The name of the output file
        std::string outputFile{"a.out"};
        /// The entry symbol
        std::string entrySymbol{"_start"};
        /// 1 if linking against shared libraries is enabled
        int dynamicEnabled{true};
        std::stack<int> sharedLibsStack;
        /// Stores the names of all passed files, both libraries and objects
        std::vector<LibSpecs> libraries;
        /// The input file names
        std::vector<std::string> inputFiles;
        /// Stores the library search path
        std::vector<std::string> searchdirs;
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