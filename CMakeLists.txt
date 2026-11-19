cmake_minimum_required(VERSION 3.20)
project(GroundControlRE C CXX)

# Recompilation target: the decompiled gc.exe, cleaned TU by TU under src/game/.
# Reference binary for comparison: the original gc.exe (not included).
# Windows 10/11 cross builds use a mingw toolchain file (toolchain-mingw.cmake).

# Original was MSVC6-era C++98; local gcc needs >= C++11 for its own headers.
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED OFF)

add_executable(gc src/game/main.cpp src/game/sdf.c src/game/sdf_dir.c)
