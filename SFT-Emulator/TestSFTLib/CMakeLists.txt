# Linux build of TestSFTLib (the emulator of the SFT board, SFTLib, and its tests).
#
# Builds 32-bit (-m32, needs g++-multilib) by default.  Add -DBASELIB_64=ON
# for a 64-bit build, in its own build directory:
#
#   cmake -S SFT65/SFT-Emulator/TestSFTLib -B build/TestSFTLib64 -DBASELIB_64=ON
#
#   cmake -S SFT65/SFT-Emulator/TestSFTLib -B build/TestSFTLib -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build/TestSFTLib
#   ctest --test-dir build/TestSFTLib -V
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# The targets are read from SFTEmulator.sln, the solution it is a project of (codaphela_solution): the libraries its
# GCC-x64 rows build, each one's sources from its .vcxproj, so Visual Studio stays the source of truth.  Building
# re-runs the configure step when the solution or a project changes.  Only the libraries the project references are
# built (REFERENCED).

cmake_minimum_required(VERSION 3.24)
project(TestSFTLib CXX)


# The emulator is in the SFT65 repository, which is beside CommonLibraries.
get_filename_component(EMULATOR_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../../CommonLibraries/CMake/Codaphela.cmake")

codaphela_options("${COMMON_DIR}" "${EMULATOR_ROOT}")

codaphela_solution("${EMULATOR_ROOT}/SFTEmulator.sln" TESTS TestSFTLib REFERENCED)
