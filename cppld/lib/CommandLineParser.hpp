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
    /// Represents the effects of the command line args
    struct Settings {
        /// The name of the output file
        std::string_view outputFile{"a.out"};
        /// The entry symbol
        std::string_view entrySymbol{"_start"};
        /// True if linking against shared libraries is enabled
        bool sharedLibs{true};
        std::stack<bool> sharedLibsStack;
        /// True if generation of .eh_frame_hdr enabled
        bool ehFrameHdr{false};
        /// Stores the files to be linked agains
        //TODO don't store names, open them
        std::vector<std::string_view> files;
        /// Stores the libraries
        // TODO mayve use struct
        std::vector<std::string_view> libs;
        /// Stores the library search path
        std::vector<std::string_view> searchdirs;
    };
    //---------------------------------------------------------------------------
    private:
    //---------------------------------------------------------------------------
    /// Stores the parsed command line arguments
    Settings settings;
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
    void parseArguments(std::vector<std::string_view>&);

    void addFile();
    void addLibrary();
    //---------------------------------------------------------------------------
};
//---------------------------------------------------------------------------
} // namespace cppld
//---------------------------------------------------------------------------
#endif