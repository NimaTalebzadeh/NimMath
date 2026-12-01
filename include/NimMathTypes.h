#pragma once

#include <stddef.h>

/* NimMath -- native C++ mathematics engine for Windows x64 (MSVC, C++20).
 * Public types. C-compatible; usable from any language that can call a
 * cdecl C ABI on x64 (where __cdecl names are undecorated). */

#ifdef NIM_MATH_EXPORTS
#define NIM_API __declspec(dllexport)
#else
#define NIM_API __declspec(dllimport)
#endif

/* Calling convention of every exported function and of every pointer
 * obtained from GetProcAddress. */
#define NIM_CALL __cdecl

/* Error codes reported by NimMath_GetLastErrorCode().
 * Every exported function clears the code on entry and sets it on failure.
 * On failure the function returns NaN (floating-point result), 0 (integer or
 * count result) or -1 (predicate result), and the error code is authoritative. */
typedef enum NimErrorCode
{
    NIM_OK                     = 0,
    NIM_ERR_DIVISION_BY_ZERO   = 1,
    NIM_ERR_DOMAIN             = 2,
    NIM_ERR_OVERFLOW           = 3,
    NIM_ERR_UNDERFLOW          = 4,
    NIM_ERR_INVALID_ARGUMENT   = 5,
    NIM_ERR_INVALID_ANGLE_MODE = 6,
    NIM_ERR_EMPTY_INPUT        = 7,
    NIM_ERR_OUT_OF_MEMORY      = 8,
    NIM_ERR_NO_SOLUTION        = 9
} NimErrorCode;

/* Angle modes. Trigonometric functions interpret their argument in the
 * current mode; inverse trigonometric functions produce their result in the
 * current mode. The mode is a process-wide atomic setting (lock-free). */
typedef enum NimAngleMode
{
    NIM_ANGLE_RADIANS  = 0,
    NIM_ANGLE_DEGREES  = 1,
    NIM_ANGLE_GRADIANS = 2
} NimAngleMode;

/* Identifiers accepted by NimMath_GetConstant(). */
typedef enum NimConstant
{
    NIM_CONST_PI               = 0,
    NIM_CONST_TAU              = 1,
    NIM_CONST_E                = 2,
    NIM_CONST_SQRT2            = 3,
    NIM_CONST_SQRT3            = 4,
    NIM_CONST_LN2              = 5,
    NIM_CONST_LN10             = 6,
    NIM_CONST_LOG2E            = 7,
    NIM_CONST_LOG10E           = 8,
    NIM_CONST_PHI              = 9,
    NIM_CONST_EULER_MASCHERONI = 10,
    NIM_CONST_COUNT            = 11
} NimConstant;