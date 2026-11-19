cmake_minimum_required(VERSION 3.20)
project(GroundControlRE C CXX)

# Recompilation target: the decompiled gc.exe, cleaned TU by TU under src/game/.
# Reference binary for comparison: the original gc.exe (not included).
# Windows 10/11 cross builds use a mingw toolchain file (toolchain-mingw.cmake).

set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED OFF)

add_executable(gc src/game/main.cpp)
