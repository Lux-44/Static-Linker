#include "lib/CommandLineParser.hpp"
#include <cerrno>
#include <iostream>
#include <getopt.h>
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
CommandLineParser::Settings CommandLineParser::parseArguments(int argc, char** argv)
// Parses the command line arguments
{
    Settings settings;
    /// 1 iff linking against shared libraries is enabled
    int dynEnabled{1};
    /// Internal stack of states of the dynEnabled variable
    std::stack<int> dynStack;
    int c;
    while (true) {
        int option_index = 0;
        static struct option long_options[] =
            {
                {"output", required_argument, nullptr, 'o'},
                {"entry", required_argument, nullptr, 'e'},
                {"library", required_argument, nullptr, 'l'},
                {"library-path", required_argument, nullptr, 'L'},
                {"Bstatic", no_argument, &dynEnabled, 0},
                {"dn", no_argument, &dynEnabled, 0},
                {"non_shared", no_argument, &dynEnabled, 0},
                {"static", no_argument, &dynEnabled, 0},
                {"Bdynamic", no_argument, &dynEnabled, 1},
                {"dy", no_argument, &dynEnabled, 1},
                {"call_shared", no_argument, &dynEnabled, 1},
                {"push-state", no_argument, nullptr, 0},
                {"pop-state", no_argument, nullptr, 0},
                {"eh-frame-hdr", no_argument, nullptr, 0},
                {"build-id", optional_argument, nullptr, 0},
                {"z", required_argument, nullptr, 'z'},
                {"no-eh-frame-hdr", no_argument, nullptr, 0},
                {"start-group", no_argument, nullptr, 0},
                {"end-group", no_argument, nullptr, 0},
                {"plugin", required_argument, nullptr, 0},
                {"plugin-opt", required_argument, nullptr, 0},
                {"add-needed", no_argument, nullptr, 0},
                {"no-add-needed", no_argument, nullptr, 0},
                {"as-needed", no_argument, nullptr, 0},
                {"no-as-needed", no_argument, nullptr, 0},
                {"dynamic-linker", required_argument, nullptr, 0},
                {"no-dynamic-linker", no_argument, nullptr, 0},
                {"nostdlib", no_argument, nullptr, 0},
                {"m", no_argument, nullptr, 0},
                {"hash-style", no_argument, nullptr, 0},
                {nullptr, 0, nullptr, 0}};

        c = getopt_long_only(argc, argv, "-:o:e:l:L:z:", long_options, &option_index);
        if (c == -1)
            break;

        switch (c) {
            case 0:
                if (std::string_view(long_options[option_index].name) == "push-state") {
                    dynStack.push(dynEnabled);
                } else if (std::string_view(long_options[option_index].name) == "pop-state") {
                    if (!dynStack.empty()) {
                        dynEnabled = dynStack.top();
                        dynStack.pop();
                    }
                } else if (std::string_view(long_options[option_index].name) == "eh-frame-hdr") {
                    std::cerr << "ERROR: --eh-frame-hdr is unsupported" << std::endl;
                    errno = EINVAL;
                    return settings;
                } else if (std::string_view(long_options[option_index].name) == "build-id") {
                    if (optarg && std::string_view{optarg} != "none") {
                        std::cerr << "ERROR: unsupported argument " << optarg << " for --build-id" << std::endl;
                        errno = EINVAL;
                        return settings;
                    }
                }
                break;

            case 'o':
                settings.outputFile = optarg;
                //std::cout << "out file " << optarg << std::endl;
                break;

            case 'e':
                settings.entrySymbol = optarg;
                //std::cout << "entry " << optarg << std::endl;
                break;

            case 'l':
                //std::cout << "lib " << optarg << std::endl;
                settings.inputFiles.emplace_back(optarg, dynEnabled, true);
                break;

            case 'L':
                //  std::cout << "libpath " << optarg << std::endl;
                settings.searchDirs.emplace_back(optarg);
                break;

            case 'z':
                std::cout << "z " << optarg << std::endl;
                // relro is added as an ignored argument to enable testing with musl
                if (std::string_view{optarg} == "relro") {
                    std::cerr << "WARNING: relro is and unsupported argument for -z that is ignored for testing purposes" << std::endl;
                } else if (std::string_view{optarg} != "now" && std::string_view{optarg} != "noexecstack") {
                    std::cerr << "ERROR: unsupported argument " << optarg << " for -z" << std::endl;
                    errno = EINVAL;
                    return settings;
                }
                break;

            case '?':
                std::cerr << "ERROR: unknown option " << optopt << std::endl;
                errno = EINVAL;
                return settings;
                break;

            case ':':
                std::cerr << "ERROR: missing option for " << optopt << std::endl;
                errno = EINVAL;
                return settings;
                break;

            case 1:
                // File or archive
                settings.inputFiles.emplace_back(optarg, dynEnabled, false);
                //  std::cout << "emplacing " << optarg << std::endl;
                break;

            default:
                std::cerr << "ERROR: getopt returned " << c << std::endl;
                errno = EINVAL;
                return settings;
        }
    }
    return settings;
}
//---------------------------------------------------------------------------
} // namespace cppld
