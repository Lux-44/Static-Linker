#include "lib/LinkerDriver.hpp"
namespace cppld {
void LinkerDriver::link(std::vector<std::string_view>& args) {
    cli.parseArguments(args);
}
} // namespace cppld
