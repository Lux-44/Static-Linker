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
        std::string libName;
        bool dynamicEnabled{true};
        LibSpecs(std::string&& libName, bool dynamicEnabled) : libName(libName), dynamicEnabled(dynamicEnabled) {}
        bool operator==(const LibSpecs& other) const { return libName == other.libName && dynamicEnabled == other.dynamicEnabled; }
    };
    //---------------------------------------------------------------------------
    /// Represents the effects of the command line args
    struct Settings {
        /// The name of the output file
        std::string_view outputFile{"a.out"};
        /// The entry symbol
        std::string_view entrySymbol{"_start"};
        /// True if linking against shared libraries is enabled
        bool dynamicEnabled{true};
        std::stack<bool> sharedLibsStack;
        //TODO make sets
        /// Stores the names of all passed files, both libraries and objects
        std::vector<LibSpecs> libraries; 
        /// Names of additional libraries
        std::vector<std::string> addLibraries;
        /// The input file names
        std::vector<std::string> inputFiles;
        /// Stores the library search path
        std::vector<std::string> searchdirs;
    };
    //---------------------------------------------------------------------------
    /// Stores the parsed command line arguments
    // Settings settings;
    //---------------------------------------------------------------------------
    private:
    //---------------------------------------------------------------------------
    using noArgHandle = std::function<void(Settings&)>;
    //---------------------------------------------------------------------------
    using argHandle = std::function<void(Settings&, std::string_view)>;
    //---------------------------------------------------------------------------
    /// Options to be ignored that have no arguments
    static const std::unordered_set<std::string_view> ignoreWithoutArg;
    //---------------------------------------------------------------------------
    /// Options to be ignored that have an argument
    static const std::unordered_set<std::string_view> ignoreWithArg;
    //---------------------------------------------------------------------------
    /// Options that have no arguments, missing <file>
    static const std::unordered_map<std::string_view, noArgHandle> optsWithoutArg;
    //---------------------------------------------------------------------------
    /// Options that have one argument
    static const std::unordered_map<std::string_view, argHandle> optsWithArg;
    //---------------------------------------------------------------------------
    public:
    //---------------------------------------------------------------------------
    /// Parses the command line arguments
    Settings static parseArguments(std::vector<std::string_view>&);
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif