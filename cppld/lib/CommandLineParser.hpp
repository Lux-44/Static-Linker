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
        /// The name of the
        std::string name;
        //---------------------------------------------------------------------------
        /// 1 iff dynamic linking is enabled for this file (in case it is a library)
        int dynEnabled;
        //---------------------------------------------------------------------------
        /// If this file has been provided via the -l option
        bool pathSearchEnabled;
        //---------------------------------------------------------------------------
        FileSpecs(std::string&& name, int dynamicEnabled, bool pathSearch) : name(name), dynEnabled(dynamicEnabled), pathSearchEnabled(pathSearch) {}
        //---------------------------------------------------------------------------
    };
    //---------------------------------------------------------------------------
    /// Represents the effects of the command line args
    struct Settings {
        //---------------------------------------------------------------------------
        /// The name of the output file
        std::string outputFile;
        //---------------------------------------------------------------------------
        /// The entry symbol
        std::string entrySymbol;
        //---------------------------------------------------------------------------
        /// 1 iff linking against shared libraries is enabled
        int dynEnabled;
        //---------------------------------------------------------------------------
        /// Internal stack of states of the dynEnabled variable
        std::stack<int> dynStack;
        //---------------------------------------------------------------------------
        /// Stores  all passed files, both libraries and objects
        std::vector<FileSpecs> inputFiles;
        //---------------------------------------------------------------------------
        /// Stores the library search path
        std::vector<std::string> searchDirs;
        //---------------------------------------------------------------------------
        Settings() : outputFile("a.out"), entrySymbol("_start"), dynEnabled(1) {}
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