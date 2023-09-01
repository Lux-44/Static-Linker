#include "lib/CommandLineParser.hpp"
#include <cerrno>
#include <iostream>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
CommandLineParser::Settings CommandLineParser::parseArguments(std::vector<std::string_view>& args) {
    Settings settings;
    for (size_t i{0}; i < args.size(); ++i) {
        // If the option is to be ignored and has no argument, continue looping
        if (ignoreWithoutArg.find(args[i]) != ignoreWithoutArg.end()) {
            continue;
        }
        // If the option is implemented but has no argument
        if (auto findOpt{optsWithoutArg.find(args[i])}; findOpt != optsWithoutArg.end()) {
            findOpt->second(settings);
            if (errno == EINVAL) {
                return settings;
            }
            continue;
        }
        // Else the option has an argument, either separated by '=' or in argv
        auto pos{args[i].find('=')};
        // Check if there is a '=' in the option
        if (pos != std::string_view::npos) {
            // If the option is to be ignored, continue looping
            if (ignoreWithArg.find(args[i].substr(0, pos)) != ignoreWithArg.end()) {
                continue;
            }
            // Check for options with an arg
            if (auto findOpt{optsWithArg.find(args[i].substr(0, pos))}; findOpt != optsWithArg.end()) {
                if (auto arg{args[i].substr(pos + 1)}; !arg.empty()) {
                    findOpt->second(settings, arg);
                    if (errno == EINVAL) {
                        return settings;
                    }
                    continue;
                }
            }
        } else {
            // If the option is to be ignored, continue looping
            if (auto findOpt{ignoreWithArg.find(args[i])}; findOpt != ignoreWithArg.end()) {
                if (++i < args.size()) {
                    continue;
                } else {
                    // Missing argument
                    errno = EINVAL;
                    std::cerr << "ERROR: argument of option " << args[i - 1] << " missing" << std::endl;
                    return settings;
                }
            }
            // Check for options with an arg
            else if (auto findOpt{optsWithArg.find(args[i])}; findOpt != optsWithArg.end()) {
                if (++i < args.size()) {
                    findOpt->second(settings, args[i]);
                    if (errno == EINVAL) {
                        return settings;
                    }
                    continue;
                } else {
                    // Missing argument
                    errno = EINVAL;
                    std::cerr << "ERROR: argument of option " << args[i - 1] << " missing" << std::endl;
                    return settings;
                }
            }
        }
        // add unrecognized arguments as potential files
        settings.inputFiles.emplace_back(args[i]);
    }
    return settings;
}
//---------------------------------------------------------------------------
const std::unordered_set<std::string_view> CommandLineParser::ignoreWithoutArg{
    "--start-group", "--end-group", "--add-needed", "--no-add-needed", "--as-needed",
    "--no-as-needed", "--no-dynamic-linker", "-nostdlib", "--dynamic-linker", "--build-id", "--no-eh-frame-hdr"};
//---------------------------------------------------------------------------
const std::unordered_set<std::string_view> CommandLineParser::ignoreWithArg{
    "--hash-style", "-hash-style", "-m", "--dynamic-linker", "-dynamic-linker", "--plugin", "-plugin", "-plugin-opt", "--plugin-opt"};
//---------------------------------------------------------------------------
const std::unordered_map<std::string_view, CommandLineParser::noArgHandle>
    CommandLineParser::optsWithoutArg = {
        {"-Bstatic", [](Settings& s) { s.dynamicEnabled = false; }},
        {"-dn", [](Settings& s) { s.dynamicEnabled = false; }},
        {"-non_shared", [](Settings& s) { s.dynamicEnabled = false; }},
        {"-static", [](Settings& s) { s.dynamicEnabled = false; }},
        {"-Bdynamic", [](Settings& s) { s.dynamicEnabled = true; }},
        {"-dy", [](Settings& s) { s.dynamicEnabled = true; }},
        {"-call_shared", [](Settings& s) { s.dynamicEnabled = true; }},
        {"--push-state", [](Settings& s) {
             s.sharedLibsStack.push(s.dynamicEnabled);
         }},
        {"--pop-state", [](Settings& s) {
             if (!s.sharedLibsStack.empty()) {
                 s.dynamicEnabled = s.sharedLibsStack.top();
                 s.sharedLibsStack.pop();
             }
         }},
        {"--eh-frame-hdr", []([[maybe_unused]] Settings& s) {
             // here be error
             errno = EINVAL;
             std::cerr << "ERROR: --eh-frame-hdr is unsupported" << std::endl;
         }}};
//---------------------------------------------------------------------------
const std::unordered_map<std::string_view, CommandLineParser::argHandle> CommandLineParser::optsWithArg = {
    {"-o", [](Settings& s, std::string_view arg) {
         s.outputFile = arg;
     }},
    {"--output", [](Settings& s, std::string_view arg) {
         s.outputFile = arg;
     }},
    {"-e", [](Settings& s, std::string_view arg) {
         s.entrySymbol = arg;
     }},
    {"--entry", [](Settings& s, std::string_view arg) {
         s.entrySymbol = arg;
     }},
    {"-l", [](Settings& s, std::string_view arg) {
         s.libraries.emplace_back(std::string{arg}, s.dynamicEnabled);
     }},
    {"--library", [](Settings& s, std::string_view arg) {
         s.libraries.emplace_back(std::string{arg}, s.dynamicEnabled);
     }},
    {"-L", [](Settings& s, std::string_view arg) {
         s.searchdirs.emplace_back(arg);
     }},
    {"--library-path", [](Settings& s, std::string_view arg) {
         s.searchdirs.emplace_back(arg);
     }},
    {"-z", []([[maybe_unused]] Settings& s, std::string_view arg) {
         if (arg != "now" && arg != "noexecstack") {
             //TODO error
             errno = EINVAL;
             std::cerr << "ERROR: unsupported argument " << arg << " for -z" << std::endl;
         }
     }},
    {"--build-id", []([[maybe_unused]] Settings& s, std::string_view arg) {
         if (arg != "none") {
             //TODO error
             errno = EINVAL;
             std::cerr << "ERROR: unsupported argument " << arg << " for --build-id" << std::endl;
         }
     }}};
//---------------------------------------------------------------------------
} // namespace cppld
