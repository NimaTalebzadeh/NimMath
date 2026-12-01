# NimMath

Native C++20 mathematics engine for Windows x64, built with MSVC. It is a DLL whose
exports are a stable `extern "C"` ABI (callable via `LoadLibraryA` + `GetProcAddress`
from any language) and whose internals are ordinary C++20. A header-only C++20 client
(`NimMath.hpp`) sits on top of that ABI for C++ consumers.

No external dependencies. No .NET, no C++/CLI, no managed code.

## Layout

```
include/
  NimMathTypes.h        Public enums: error codes, angle modes, constants (C)
  NimMath.h             Public C ABI declarations (extern "C")
  NimMathInternal.h     Internal C++ core declarations (not exported)
  NimMath.hpp           Header-only C++20 client (loads the DLL)
src/
  Arithmetic.cpp        add, subtract, multiply, divide, modulo, ...
  Powers.cpp            power, roots, square, cube, exp
  Trigonometry.cpp      sin ... arccsc, atan2
  Hyperbolic.cpp        sinh ... arcsch
  Logarithms.cpp        log, log10, log2, logbase, exp10, log1p, expm1
  Combinatorics.cpp     factorial, permutations, combinations, gcd, fibonacci, ...
  NumberTheory.cpp      primality, factorisation, modular arithmetic, totient
  Statistics.cpp        mean, median, mode, variance, stddev, sum, ...
  SpecialFunctions.cpp  gamma, log-gamma, erf, erfc, erf-inverse, besselj, hypot
  Rounding.cpp          floor, ceil, round, trunc, dms conversion
  Constants.cpp         pi, tau, e, sqrt2, ...
  Exports.cpp           the extern "C" ABI layer (the only exported symbols)
TestApp/main.cpp        interactive scientific calculator (dynamic loading)
Tests/tests.cpp         assertion suite (dynamic loading)
build.bat               MSVC build script
```

## Build

From an **x64 Native Tools Command Prompt for Visual Studio**, in the project root:

```powershell
.\build.bat
```

The script locates `vcvars64.bat` automatically if `cl.exe` is not already on `PATH`.
It builds `build\NimMath.dll`, `build\Calculator.exe` and `build\NimMathTests.exe`.
The executables are **not** linked against `NimMath.lib`; they resolve the DLL at
runtime with `LoadLibraryA`/`GetProcAddress`.

## Run

```powershell
.\build\Calculator.exe
.\build\NimMathTests.exe
```

## Architecture

Two layers, deliberately separated:

1. **`extern "C"` ABI** (`src/Exports.cpp`, `include/NimMath.h`). Every exported
   symbol is C-linkage with `__cdecl` and an undecorated name, so `GetProcAddress`
   finds it. Each export is a trampoline: it calls the C++ core inside a
   `try/catch`, then converts any thrown exception into a per-thread error code plus a
   sentinel value. No exception ever crosses the module boundary.

2. **C++20 core** (`src/*.cpp` except `Exports.cpp`, `include/NimMathInternal.h`).
   Plain C++ in `namespace nim`, using `std::numbers`, `std::span`, `<atomic>`,
   `constexpr`, and exceptions for errors.

### Error model

- Error state is **per-thread** (`thread_local`). Concurrent callers never disturb
  each other; no locking on the hot path.
- The angle mode is a **lock-free atomic** (`std::atomic<int>`).
- Every export clears the error on entry and sets it on failure.
- Sentinels: `NaN` for floating-point, `0` for counts and predicates, `-1` for
  `IsPrime`/`IsDivisible` on error. Always read the error code rather than testing
  for `NaN` alone.

Error codes (`NimErrorCode` in `NimMathTypes.h`): `NIM_OK`,
`NIM_ERR_DIVISION_BY_ZERO`, `NIM_ERR_DOMAIN`, `NIM_ERR_OVERFLOW`,
`NIM_ERR_UNDERFLOW`, `NIM_ERR_INVALID_ARGUMENT`, `NIM_ERR_INVALID_ANGLE_MODE`,
`NIM_ERR_EMPTY_INPUT`, `NIM_ERR_OUT_OF_MEMORY`, `NIM_ERR_NO_SOLUTION`.

## Doing math from C++

```cpp
#include "NimMath.hpp"

auto engine = nim::Engine::make();          // loads NimMath.dll
if (!engine) { /* DLL missing */ return 1; }

engine->setAngleMode(nim::NIM_ANGLE_DEGREES);
auto v = engine->sin(30.0);                 // std::optional<double> == 0.5
if (!v)
    std::cout << engine->lastErrorMessage();
```

Each method returns `std::optional`; an empty optional carries the engine's error.

## Doing math from the raw C ABI (any language)

```c
HMODULE dll = LoadLibraryA("NimMath.dll");
double (__cdecl *pSin)(double) = (double (__cdecl *)(double))GetProcAddress(dll, "Sin");
double r = pSin(1.5707963267948966);       // 1.0
FreeLibrary(dll);
```

The TestApp and the test suite are working examples of this pattern, including
graceful handling of a missing DLL and missing exports.

## Documented exports

See `include/NimMath.h` for the full, commented list. Summary:

| Group | Exports |
|---|---|
| Errors | `NimMath_GetLastErrorCode`, `NimMath_GetLastErrorMessage`, `NimMath_ClearLastError` |
| Constants | `NimMath_GetConstant` |
| Angle mode | `NimMath_SetAngleMode`, `NimMath_GetAngleMode` |
| Arithmetic | `Add`, `Subtract`, `Multiply`, `Divide`, `Modulo`, `Abs`, `Negate`, `Reciprocal`, `Minimum`, `Maximum`, `Clamp`, `Sign`, `Remainder` |
| Powers | `Power`, `SquareRoot`, `CubeRoot`, `NthRoot`, `Square`, `Cube`, `Exp` |
| Trigonometry | `Sin`, `Cos`, `Tan`, `Cot`, `Sec`, `Csc`, `ArcSin`, `ArcCos`, `ArcTan`, `ArcCot`, `ArcSec`, `ArcCsc`, `ArcTan2` |
| Hyperbolic | `Sinh`..`Acsch` |
| Logarithms | `Log`, `Log10`, `Log2`, `LogBase`, `Exp10`, `Exp2`, `Log1p`, `Expm1` |
| Combinatorics | `Factorial`, `DoubleFactorial`, `Permutations`, `Combinations`, `Binomial`, `Gcd`, `Lcm`, `Fibonacci`, `IntPow` |
| Number theory | `IsPrime`, `PrimeFactors`, `NextPrime`, `PreviousPrime`, `IsDivisible`, `ModPow`, `ModInverse`, `Totient` |
| Rounding | `Floor`, `Ceil`, `Round`, `Truncate`, `FractionalPart`, `DegreesToRadians`, `RadiansToDegrees`, `DegreesToDms`, `DmsToDegrees` |
| Statistics | `Mean`, `Median`, `Mode`, `Variance`, `StdDev`, `PopulationVariance`, `SampleVariance`, `Sum`, `Product`, `ArrayMin`, `ArrayMax` |
| Special | `Gamma`, `LogGamma`, `Erf`, `Erfc`, `ErfInv`, `BesselJ`, `Hypot` |

## Portability

`Calculator.exe` and `NimMath.dll` are built with `/MT` (static C runtime), so they
import only `KERNEL32.dll`. To run on another Windows x64 machine, copy the two files
together into the same folder:

```
Calculator.exe
NimMath.dll
```

Nothing else is required — no Visual C++ Redistributable, no .NET, no DLL search-path
setup. `Calculator.exe` looks for `NimMath.dll` in its own directory by default
(LoadLibrary's standard search order), so keeping them side by side is enough.
Because the DLL is a native x64 binary, the host must be 64-bit Windows.

## Notes on accuracy

- Floating point is `double`. `BesselJ` is evaluated in `long double`.
- `Gamma` uses the Lanczos approximation with reflection; `Erf`/`Erfc` are the
  platform `std::erf`/`std::erfc`; `ErfInv` is Newton refinement of an analytic
  initial guess (accurate to roughly full double precision).
- Variance and standard deviation use Welford's one-pass algorithm. `Variance`
  and `StdDev` report the **sample** statistics; `PopulationVariance` is
  explicit.
- This is not arbitrary precision. It is a double-precision engine.