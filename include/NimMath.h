#pragma once

/* NimMath -- native C++ mathematics engine.
 *
 * Public API. Every function below is exported with C linkage and __cdecl, so
 * names are stable and resolvable with GetProcAddress("...") from any language.
 *
 * Conventions
 * -----------
 * - Floating-point results are `double`. Integer-domain results are reported as
 *   double so a single error sentinel is possible; the integer value is exact
 *   whenever the error code is NIM_OK.
 * - Every exported function clears the per-thread error state on entry and sets
 *   it on failure.
 * - Failure sentinels: NaN for double results, 0 for counts and predicates,
 *   -1 for sign-style predicates (IsPrime, IsDivisible). Always consult
 *   NimMath_GetLastErrorCode() rather than testing for NaN alone.
 * - No function throws; errors never cross the ABI as exceptions.
 * - All functions are safe to call concurrently; error state is per-thread and
 *   the angle mode is a lock-free atomic.
 *
 * The original six exports (Add, Subtract, Multiply, Divide, Power, Factorial)
 * keep their exact original names and signatures.
 */

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "NimMathTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------- errors */

NIM_API NimErrorCode NIM_CALL NimMath_GetLastErrorCode(void);
/* Static string owned by the DLL; valid for the lifetime of the module. */
NIM_API const char*  NIM_CALL NimMath_GetLastErrorMessage(void);
NIM_API void         NIM_CALL NimMath_ClearLastError(void);

/* ------------------------------------------------------------- constants */

/* Returns NaN and sets NIM_ERR_INVALID_ARGUMENT for an unknown identifier. */
NIM_API double NIM_CALL NimMath_GetConstant(int constantId);

/* ------------------------------------------------------------ angle mode */

/* Returns 0 on success, NIM_ERR_INVALID_ANGLE_MODE otherwise. */
NIM_API int NIM_CALL NimMath_SetAngleMode(int mode);
NIM_API int NIM_CALL NimMath_GetAngleMode(void);

/* ------------------------------------------------------ basic arithmetic */

NIM_API double NIM_CALL Add(double a, double b);
NIM_API double NIM_CALL Subtract(double a, double b);
NIM_API double NIM_CALL Multiply(double a, double b);
NIM_API double NIM_CALL Divide(double a, double b);
NIM_API double NIM_CALL Modulo(double a, double b);
NIM_API double NIM_CALL Abs(double x);
NIM_API double NIM_CALL Negate(double x);
NIM_API double NIM_CALL Reciprocal(double x);
NIM_API double NIM_CALL Minimum(double a, double b);
NIM_API double NIM_CALL Maximum(double a, double b);
NIM_API double NIM_CALL Clamp(double x, double lo, double hi);
NIM_API double NIM_CALL Sign(double x);
NIM_API double NIM_CALL Remainder(double a, double b);

/* ------------------------------------------------------- powers and roots */

NIM_API double NIM_CALL Power(double base, double exponent);
NIM_API double NIM_CALL SquareRoot(double x);
NIM_API double NIM_CALL CubeRoot(double x);
NIM_API double NIM_CALL NthRoot(double x, double n);
NIM_API double NIM_CALL Square(double x);
NIM_API double NIM_CALL Cube(double x);
NIM_API double NIM_CALL Exp(double x);

/* ------------------------------------------------------- trigonometry */

NIM_API double NIM_CALL Sin(double x);
NIM_API double NIM_CALL Cos(double x);
NIM_API double NIM_CALL Tan(double x);
NIM_API double NIM_CALL Cot(double x);
NIM_API double NIM_CALL Sec(double x);
NIM_API double NIM_CALL Csc(double x);
NIM_API double NIM_CALL ArcSin(double x);
NIM_API double NIM_CALL ArcCos(double x);
NIM_API double NIM_CALL ArcTan(double x);
NIM_API double NIM_CALL ArcCot(double x);
NIM_API double NIM_CALL ArcSec(double x);
NIM_API double NIM_CALL ArcCsc(double x);
NIM_API double NIM_CALL ArcTan2(double y, double x);

/* --------------------------------------------------------- hyperbolic */

NIM_API double NIM_CALL Sinh(double x);
NIM_API double NIM_CALL Cosh(double x);
NIM_API double NIM_CALL Tanh(double x);
NIM_API double NIM_CALL Coth(double x);
NIM_API double NIM_CALL Sech(double x);
NIM_API double NIM_CALL Csch(double x);
NIM_API double NIM_CALL Asinh(double x);
NIM_API double NIM_CALL Acosh(double x);
NIM_API double NIM_CALL Atanh(double x);
NIM_API double NIM_CALL Acoth(double x);
NIM_API double NIM_CALL Asech(double x);
NIM_API double NIM_CALL Acsch(double x);

/* ------------------------------------------- logarithms and exponentials */

NIM_API double NIM_CALL Log(double x);
NIM_API double NIM_CALL Log10(double x);
NIM_API double NIM_CALL Log2(double x);
NIM_API double NIM_CALL LogBase(double x, double base);
NIM_API double NIM_CALL Exp10(double x);
NIM_API double NIM_CALL Exp2(double x);
NIM_API double NIM_CALL Log1p(double x);
NIM_API double NIM_CALL Expm1(double x);

/* -------------------------------------- factorials and combinatorics */

NIM_API double NIM_CALL Factorial(unsigned int n);
NIM_API double NIM_CALL DoubleFactorial(unsigned int n);
NIM_API double NIM_CALL Permutations(unsigned int n, unsigned int k);
NIM_API double NIM_CALL Combinations(unsigned int n, unsigned int k);
NIM_API double NIM_CALL Binomial(unsigned int n, unsigned int k);
NIM_API double NIM_CALL Gcd(unsigned long long a, unsigned long long b);
NIM_API double NIM_CALL Lcm(unsigned long long a, unsigned long long b);
NIM_API double NIM_CALL Fibonacci(unsigned int n);
NIM_API double NIM_CALL IntPow(long long base, unsigned int exponent);

/* ---------------------------------------------------------- number theory */

/* 1 = prime, 0 = composite or < 2. */
NIM_API int NIM_CALL IsPrime(unsigned long long n);
/* Writes the distinct prime factors of n into `out` (at most `capacity`) in
 * ascending order and returns the count, or 0 on failure / capacity too small. */
NIM_API unsigned int NIM_CALL PrimeFactors(unsigned long long n,
                                           unsigned long long* out,
                                           unsigned int capacity);
/* Next strictly-greater prime; 0 and NIM_ERR_NO_SOLUTION if none below 2^64. */
NIM_API unsigned long long NIM_CALL NextPrime(unsigned long long n);
/* Previous strictly-smaller prime; 0 and NIM_ERR_NO_SOLUTION if none. */
NIM_API unsigned long long NIM_CALL PreviousPrime(unsigned long long n);
/* 1 if a is evenly divisible by b, 0 if not, -1 on error (b == 0). */
NIM_API int NIM_CALL IsDivisible(unsigned long long a, unsigned long long b);
NIM_API unsigned long long NIM_CALL ModPow(unsigned long long base,
                                           unsigned long long exponent,
                                           unsigned long long modulus);
NIM_API unsigned long long NIM_CALL ModInverse(unsigned long long a,
                                               unsigned long long modulus);
NIM_API unsigned long long NIM_CALL Totient(unsigned long long n);

/* ------------------------------------------------------- rounding */

NIM_API double NIM_CALL Floor(double x);
NIM_API double NIM_CALL Ceil(double x);
NIM_API double NIM_CALL Round(double x);
NIM_API double NIM_CALL Truncate(double x);
NIM_API double NIM_CALL FractionalPart(double x);
NIM_API double NIM_CALL RadiansToDegrees(double x);
NIM_API double NIM_CALL DegreesToRadians(double x);

/* ------------------------------------------------------- statistics */

NIM_API double NIM_CALL Mean(const double* values, unsigned int count);
NIM_API double NIM_CALL Median(const double* values, unsigned int count);
NIM_API double NIM_CALL Mode(const double* values, unsigned int count);
NIM_API double NIM_CALL Variance(const double* values, unsigned int count);
NIM_API double NIM_CALL StdDev(const double* values, unsigned int count);
NIM_API double NIM_CALL PopulationVariance(const double* values, unsigned int count);
NIM_API double NIM_CALL SampleVariance(const double* values, unsigned int count);
NIM_API double NIM_CALL Sum(const double* values, unsigned int count);
NIM_API double NIM_CALL Product(const double* values, unsigned int count);
NIM_API double NIM_CALL ArrayMin(const double* values, unsigned int count);
NIM_API double NIM_CALL ArrayMax(const double* values, unsigned int count);

/* ---------------------------------------------------- special functions */

NIM_API double NIM_CALL Gamma(double x);
NIM_API double NIM_CALL LogGamma(double x);
NIM_API double NIM_CALL Erf(double x);
NIM_API double NIM_CALL Erfc(double x);
/* Inverse of the error function on (-1, 1). */
NIM_API double NIM_CALL ErfInv(double p);
/* Bessel function of the first kind, integer order. */
NIM_API double NIM_CALL BesselJ(int order, double x);
NIM_API double NIM_CALL Hypot(double a, double b);

/* ------------------------------------------ extended special functions */

NIM_API double NIM_CALL Beta(double a, double b);
NIM_API double NIM_CALL LogBeta(double a, double b);
/* Regularised incomplete gamma P(a,x) and its complement Q(a,x). */
NIM_API double NIM_CALL IncompleteGamma(double a, double x);
NIM_API double NIM_CALL IncompleteGammaUpper(double a, double x);
/* Regularised incomplete beta I_x(a,b). */
NIM_API double NIM_CALL IncompleteBeta(double a, double b, double x);
NIM_API double NIM_CALL LegendreP(int n, double x);
NIM_API double NIM_CALL SphericalBesselJ(int n, double x);
NIM_API double NIM_CALL SphericalBesselY(int n, double x);

/* ---------------------------------------------------- distributions */

NIM_API double NIM_CALL NormPDF(double x);
NIM_API double NIM_CALL NormCDF(double x);
NIM_API double NIM_CALL NormInv(double p);
NIM_API double NIM_CALL ChiSquareCDF(double x, double dof);
NIM_API double NIM_CALL ChiSquareInv(double p, double dof);
NIM_API double NIM_CALL TCDF(double t, double dof);
NIM_API double NIM_CALL TInv(double p, double dof);
NIM_API double NIM_CALL FCDF(double x, double d1, double d2);
NIM_API double NIM_CALL FInv(double p, double d1, double d2);

/* ------------------------------------------------------- misc extras */

NIM_API double NIM_CALL Sinc(double x);
NIM_API double NIM_CALL SumOfSquares(const double* values, unsigned int count);
NIM_API double NIM_CALL DotProduct(const double* a, const double* b,
                                   unsigned int count);
NIM_API double NIM_CALL MeanAbsoluteDeviation(const double* values, unsigned int count);

/* ------------------------------------------------------------ complex */

/* --------------------------------------------------- expression evaluator */

/* Evaluates an infix expression such as "sin(cos(5))+2^3" using the current
 * angle mode. Supports + - * / % ^ !, parentheses, constants (pi, e, phi, tau),
 * and named functions (sin, cos, ln, sqrt, ...). Returns NaN and sets the error
 * code on failure. */
NIM_API double NIM_CALL NimMath_Evaluate(const char* expression);

/* ------------------------------------------------------------ complex */

NIM_API NimComplex NIM_CALL ComplexAdd(NimComplex a, NimComplex b);
NIM_API NimComplex NIM_CALL ComplexSub(NimComplex a, NimComplex b);
NIM_API NimComplex NIM_CALL ComplexMul(NimComplex a, NimComplex b);
NIM_API NimComplex NIM_CALL ComplexDiv(NimComplex a, NimComplex b);
NIM_API double NIM_CALL ComplexAbs(NimComplex a);
NIM_API double NIM_CALL ComplexArg(NimComplex a);

/* --------------------------------------------------------- conversion */

/* Splits a value in degrees into degree, minute and second components; returns
 * the signed degrees part. `minutes` and `seconds` must be non-null. */
NIM_API double NIM_CALL DegreesToDms(double degrees, int* minutes, double* seconds);
NIM_API double NIM_CALL DmsToDegrees(double degrees, int minutes, double seconds);

#ifdef __cplusplus
}
#endif