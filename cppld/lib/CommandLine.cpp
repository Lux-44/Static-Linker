#include "lib/CommandLine.hpp"
#include <iostream>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
void CommandLine::parseArguments(int argc, const char* argv[]) {
    for (int i{1}; i < argc; ++i) {
        std::string_view option{argv[i]};
        // Check if it is a .o file
        if (option.size() >= 2 && option.substr(option.size() - 2) == ".o") {
            settings.files.push_back(option);
            continue;
        }
        // If the option is to be ignored and has no argument, continue looping
        if (ignoreWithoutArg.find(option) != ignoreWithoutArg.end()) {
            continue;
        }
        // If the option is implemented but has no argument
        if (auto findOpt{optsWithoutArg.find(option)}; findOpt != optsWithoutArg.end()) {
            findOpt->second(settings);
            continue;
        }
        // Else the option has an argument, either separated by '=' or in argv
        auto pos{option.find('=')};
        // Check if there is a '=' in the option
        if (pos != std::string_view::npos) {
            // If the option is to be ignored, continue looping
            if (ignoreWithArg.find(option.substr(0, pos)) != ignoreWithArg.end()) {
                continue;
            }
            // Check for options with an arg
            if (auto findOpt{optsWithArg.find(option.substr(0, pos))}; findOpt != optsWithArg.end()) {
                if (auto arg{option.substr(pos + 1)}; !arg.empty()) {
                    findOpt->second(settings, arg);
                    continue;
                }
            }
        } else {
            // If the option is to be ignored, continue looping
            if (auto findOpt{ignoreWithArg.find(option)}; findOpt != ignoreWithArg.end()) {
                if (++i < argc) {
                    continue;
                }
            }
            // Check for options with an arg
            else if (auto findOpt{optsWithArg.find(option)}; findOpt != optsWithArg.end()) {
                if (++i < argc) {
                    findOpt->second(settings, {argv[i]});
                    continue;
                }
            }
        }
        // here be error
        std::cerr << "unrecognized option" << std::endl;
    }
}
//TODO ignore everything between start and end group?
//TODO <file> what do they look like
//TODO what are archives
//TODO what is the library search path
//TODO what is .a .so .o
//TODO what does it mean to link against
//---------------------------------------------------------------------------
const std::unordered_set<std::string_view> CommandLine::ignoreWithoutArg{
    "--start-group", "--end-group", "--add-needed", "--no-add-needed", "--as-needed",
    "--no-as-needed", "--no-dynamic-linker", "-nostdlib", "--dynamic-linker", "--build-id"};
//---------------------------------------------------------------------------
const std::unordered_set<std::string_view> CommandLine::ignoreWithArg{
    "--hash-style", "-m", "--dynamic-linker", "--plugin", "--plugin-opt"};
//---------------------------------------------------------------------------
const std::unordered_map<std::string_view, CommandLine::noArgHandle>
    CommandLine::optsWithoutArg = {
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
const std::unordered_map<std::string_view, CommandLine::argHandle> CommandLine::optsWithArg = {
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
