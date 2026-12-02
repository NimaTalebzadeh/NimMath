# Builds the NimMath core as libnimmath.so plus the JNI bridge, for Android.
cmake_minimum_required(VERSION 3.22)
project(nimmath LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Core engine sources, shared verbatim with the Windows build.
set(NIM_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/Arithmetic.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/Powers.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/Trigonometry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/Hyperbolic.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/Logarithms.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/Combinatorics.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/NumberTheory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/Statistics.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/SpecialFunctions.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/SpecialExtended.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/Rounding.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/Constants.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/Expression.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src/Exports.cpp
)

add_library(nimmath SHARED ${NIM_SOURCES} nimbridge.cpp)

target_include_directories(nimmath PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../include)

# NIM_MATH_EXPORTS makes NIM_API resolve to default visibility (see NimMathTypes.h).
target_compile_definitions(nimmath PRIVATE NIM_MATH_EXPORTS NOMINMAX=1)

target_compile_options(nimmath PRIVATE
    -O2 -fvisibility=hidden -ffunction-sections -fdata-sections)

target_link_options(nimmath PRIVATE -Wl,--gc-sections)

# Link against the NDK's liblog for the JNI bridge logging, and libm.
find_library(log-lib log)
target_link_libraries(nimmath ${log-lib})