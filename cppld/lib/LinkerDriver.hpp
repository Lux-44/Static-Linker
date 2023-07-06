#ifndef H_lib_LinkerDriver
#define H_lib_LinkerDriver
//---------------------------------------------------------------------------
#include "lib/CommandLineParser.hpp"
//---------------------------------------------------------------------------
namespace cppld {
//---------------------------------------------------------------------------
/// The central component that controls the linking process
class LinkerDriver {
    //---------------------------------------------------------------------------
    CommandLineParser cli;
    //---------------------------------------------------------------------------
    public:
    void link(std::vector<std::string_view>&);
};
} // namespace cppld
//---------------------------------------------------------------------------
#endif