# Overview
This project is a simple static linker for x86‑64 Linux, it takes object files and archive to generate executables. The source code can be found in cppld/lib. Tests are located in cppld/test.

# Build
The linker is built with CMake.

# Usage
The linker supports common commandline options for linkers similar to GCC or Clang. Unsupported options are ignored.

# Testing
This project utilizes GoogleTest for testing.
The tests from TestsMusl.cpp rely on existing test files. The paths included in those tests are geared towards execution on the original gitlab ci pipeline (see gitlab-ci.yml).
In case you wish to execute the tests locally, the file also includes commented out versions for local execution (paths relative to /cpplab/final/cppld/test).
