#pragma once

#include <stddef.h>

/* NimMath -- native C++ mathematics engine.
 * Public types. C-compatible; usable from any language that can call a flat C
 * ABI. Portable across Windows (MSVC, DLL) and Android/Linux (Clang, .so): the
 * export and calling-convention macros expand appropriately per platform. */

#if defined(_WIN32)
#  ifdef NIM_MATH_EXPORTS
#    define NIM_API __declspec(dllexport)
#  else
#    define NIM_API __declspec(dllimport)
#  endif
#  define NIM_CALL __cdecl
#else
   /* GCC/Clang: default visibility so the symbol appears in the .so dynamic
    * table. The calling convention is the platform default (AAPCS on ARM). */
#  define NIM_API __attribute__((visibility("default")))
#  define NIM_CALL
#endif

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
    NIM_ERR_NO_SOLUTION        = 9,
    NIM_ERR_NO_CONVERGENCE     = 10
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
    NIM_CONST_CATALAN          = 11,
    NIM_CONST_APERY            = 12,
    NIM_CONST_LN_PI            = 13,
    NIM_CONST_SQRT_HALF        = 14,
    NIM_CONST_COUNT            = 15
} NimConstant;

/* Complex number, plain C layout so it crosses the ABI unchanged. */
typedef struct NimComplex
{
    double re;
    double im;
} NimComplex;