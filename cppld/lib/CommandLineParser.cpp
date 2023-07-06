#include "lib/CommandLineParser.hpp"
#include <iostream>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
void CommandLineParser::parseArguments(std::vector<std::string_view>& args) {
    for (size_t i{0}; i < args.size(); ++i) {
        // If the option is to be ignored and has no argument, continue looping
        if (ignoreWithoutArg.find(args[i]) != ignoreWithoutArg.end()) {
            continue;
        }
        // If the option is implemented but has no argument
        if (auto findOpt{optsWithoutArg.find(args[i])}; findOpt != optsWithoutArg.end()) {
            findOpt->second(settings);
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
                    continue;
                }
            }
        } else {
            // If the option is to be ignored, continue looping
            if (auto findOpt{ignoreWithArg.find(args[i])}; findOpt != ignoreWithArg.end()) {
                if (++i < args.size()) {
                    continue;
                }
            }
            // Check for options with an arg
            else if (auto findOpt{optsWithArg.find(args[i])}; findOpt != optsWithArg.end()) {
                if (++i < args.size()) {
                    findOpt->second(settings, {args[i]});
                    continue;
                }
            }
        }
        // here be error
        std::cerr << "unrecognized option" << std::endl;
    }
}
//TODO <file> what do they look like
//TODO what is the library search path
//---------------------------------------------------------------------------
const std::unordered_set<std::string_view> CommandLineParser::ignoreWithoutArg{
    "--start-group", "--end-group", "--add-needed", "--no-add-needed", "--as-needed",
    "--no-as-needed", "--no-dynamic-linker", "-nostdlib", "--dynamic-linker", "--build-id"};
//---------------------------------------------------------------------------
const std::unordered_set<std::string_view> CommandLineParser::ignoreWithArg{
    "--hash-style", "-m", "--dynamic-linker", "--plugin", "--plugin-opt"};
//---------------------------------------------------------------------------
const std::unordered_map<std::string_view, CommandLineParser::noArgHandle>
    CommandLineParser::optsWithoutArg = {
        {"-Bstatic", [](Settings& s) { s.sharedLibs = false; }},
        {"-dn", [](Settings& s) { s.sharedLibs = false; }},
        {"-non_shared", [](Settings& s) { s.sharedLibs = false; }},
        {"-static", [](Settings& s) { s.sharedLibs = false; }},
        {"-Bdynamic", [](Settings& s) { s.sharedLibs = true; }},
        {"-dy", [](Settings& s) { s.sharedLibs = true; }},
        {"-call_shared", [](Settings& s) { s.sharedLibs = true; }},
        {"--push-state", [](Settings& s) {
             //TODO bool stack in settings?
             s.sharedLibsStack.push(s.sharedLibs);
         }},
        {"--pop-state", [](Settings& s) {
             //TODO bool stack in settings?
             s.sharedLibs = s.sharedLibsStack.top();
             s.sharedLibsStack.pop();
         }},
        {"--eh-frame-hdr", [](Settings& s) { s.ehFrameHdr = true; }},
        {"--no-eh-frame-hdr", [](Settings& s) { s.ehFrameHdr = false; }}};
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
         //if :filename, push filename
         //if shared enabled push .so and .a
         //else push .a
         if (arg.front() == ':') {
             arg.remove_prefix(1);
             s.libs.push_back(arg);
         } else {
             if (s.sharedLibs) {
                 s.libs.emplace_back("lib" + std::string{arg} + ".so");
             }
             s.libs.emplace_back("lib" + std::string{arg} + ".a");
         }
     }},
    {"--library", [](Settings& s, std::string_view arg) {
         //if :filename, push filename
         //if shared enabled push .so and .a
         //else push .a
         if (arg.front() == ':') {
             arg.remove_prefix(1);
             s.libs.push_back(arg);
         } else {
             if (s.sharedLibs) {
                 s.libs.emplace_back("lib" + std::string{arg} + ".so");
             }
             s.libs.emplace_back("lib" + std::string{arg} + ".a");
         }
     }},
    {"-L", [](Settings& s, std::string_view arg) {
         s.searchdirs.push_back(arg);
     }},
    {"--library-path", [](Settings& s, std::string_view arg) {
         s.searchdirs.push_back(arg);
     }},
    {"-z", []([[maybe_unused]] Settings& s, std::string_view arg) {
         if (arg != "now" && arg != "noexecstack") {
             std::cerr << "error: unsupported argument for -z" << std::endl;
         }
     }},
    {"--build-id", []([[maybe_unused]] Settings& s, std::string_view arg) {
         if (arg != "none") {
             std::cerr << "error: unsupported argument for --build-id" << std::endl;
         }
     }}};
//---------------------------------------------------------------------------
} // namespace cppld
