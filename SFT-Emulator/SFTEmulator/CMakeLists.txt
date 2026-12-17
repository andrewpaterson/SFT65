# Linux build of the SFT emulator: the board (SFTLib on MicroprocessorLib's W65C816) in an X11 window (WindowLib + X11Lib).
# SFTEmulatorRef is the same emulator on WinRefLib's reference screen, drawn in memory with no display, for checks to run.
#
# 64-bit only: there is no 32-bit libX11 installed.  Needs libx11-dev.
#
#   cmake -S SFT65/SFT-Emulator/SFTEmulator -B build/SFTEmulator -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/SFTEmulator
#   cd SFT65/SFT-Emulator/SFTEmulator && ../../../build/SFTEmulator/SFTEmulator
#
# SFT_EMULATOR_SECONDS=n closes the window after n seconds.
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# The targets are read from SFTEmulator.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.  SFTEmulator.vcxproj's configurations say which
# main each program has (its Reference configuration the reference screen's), and Reference's rows build WinRefLib and
# neither X11Lib nor PulseAudioLib.

cmake_minimum_required(VERSION 3.24)
project(SFTEmulator CXX)


# The emulator is in the SFT65 repository, which is beside CommonLibraries.
get_filename_component(EMULATOR_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../../CommonLibraries/CMake/Codaphela.cmake")

codaphela_options(ONLY_64 "${COMMON_DIR}" "${EMULATOR_ROOT}" "${VULKAN_INCLUDE_DIR}")

codaphela_solution("${EMULATOR_ROOT}/SFTEmulator.sln"
	PROGRAMS SFTEmulator
	REFERENCE SFTEmulator=SFTEmulatorRef)
