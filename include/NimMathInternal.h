#pragma once

/* Internal C++ core of NimMath. Not part of the ABI.
 *
 * Design: the core is ordinary C++20 that reports failure by throwing
 * nim::Exception. The extern "C" layer in Exports.cpp catches everything at the
 * module boundary and converts it to error codes plus sentinel values, so no
 * exception ever crosses the ABI. */

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "NimMathTypes.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <exception>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace nim
{

/* ------------------------------------------------------------- errors */

class Exception : public std::exception
{
public:
    explicit Exception(NimErrorCode code) noexcept : code_(code) {}

    NimErrorCode code() const noexcept { return code_; }
    const char* what() const noexcept override;

private:
    NimErrorCode code_;
};

[[noreturn]] inline void Throw(NimErrorCode code)
{
    throw Exception(code);
}

inline void Require(bool condition, NimErrorCode code)
{
    if (!condition)
    {
        Throw(code);
    }
}

/* Per-thread ABI error state, written only by the export layer. */
inline thread_local NimErrorCode t_error = NIM_OK;

inline void Fresh() noexcept { t_error = NIM_OK; }

inline void SetError(NimErrorCode code) noexcept { t_error = code; }

inline NimErrorCode LastError() noexcept { return t_error; }

inline const char* ErrorText(NimErrorCode code) noexcept
{
    switch (code)
    {
        case NIM_OK:                     return "no error";
        case NIM_ERR_DIVISION_BY_ZERO:   return "division by zero";
        case NIM_ERR_DOMAIN:             return "argument outside the function domain";
        case NIM_ERR_OVERFLOW:           return "result overflowed the double range";
        case NIM_ERR_UNDERFLOW:          return "result underflowed to zero";
        case NIM_ERR_INVALID_ARGUMENT:   return "invalid argument";
        case NIM_ERR_INVALID_ANGLE_MODE: return "invalid angle mode";
        case NIM_ERR_EMPTY_INPUT:        return "empty array input";
        case NIM_ERR_OUT_OF_MEMORY:      return "out of memory";
        case NIM_ERR_NO_SOLUTION:        return "no solution exists";
        case NIM_ERR_NO_CONVERGENCE:     return "iteration did not converge";
    }
    return "unknown error";
}

/* Catch-all translator for an export trampoline. Writes the thread error and
 * returns the supplied sentinel. */
template <class R, class F>
R AbiCall(F&& body, R sentinel) noexcept
{
    Fresh();
    try
    {
        return body();
    }
    catch (const Exception& e)
    {
        SetError(e.code());
    }
    catch (const std::bad_alloc&)
    {
        SetError(NIM_ERR_OUT_OF_MEMORY);
    }
    catch (...)
    {
        SetError(NIM_ERR_INVALID_ARGUMENT);
    }
    return sentinel;
}

/* --------------------------------------------------------- constants */

inline constexpr double kPi    = 3.14159265358979323846264338327950288;
inline constexpr double kHalfPi = 1.57079632679489661923132169163975144;
inline constexpr double kTwoPi = 6.28318530717958647692528676655900577;
inline constexpr double kDegPerRad = 57.29577951308232087679815481410517;
inline constexpr double kRadPerDeg = 0.01745329251994329547437168059786927;
inline constexpr double kRadPerGrad = 0.015707963267948966192313216916397514;
inline constexpr double kGradPerRad = 63.661977236758134307553505349006;

/* -------------------------------------------------------- angle mode */

inline std::atomic<int>& AngleModeRef() noexcept
{
    static std::atomic<int> mode{ NIM_ANGLE_RADIANS };
    return mode;
}

inline bool IsValidAngleMode(int mode) noexcept
{
    return mode >= NIM_ANGLE_RADIANS && mode <= NIM_ANGLE_GRADIANS;
}

inline double toRadians(double x) noexcept
{
    switch (AngleModeRef().load(std::memory_order_relaxed))
    {
        case NIM_ANGLE_DEGREES:  return x * kRadPerDeg;
        case NIM_ANGLE_GRADIANS: return x * kRadPerGrad;
        default:                 return x;
    }
}

inline double fromRadians(double x) noexcept
{
    switch (AngleModeRef().load(std::memory_order_relaxed))
    {
        case NIM_ANGLE_DEGREES:  return x * kDegPerRad;
        case NIM_ANGLE_GRADIANS: return x * kGradPerRad;
        default:                 return x;
    }
}

/* ---------------------------------------------------------- helpers */

inline double checkedExp(double x)
{
    errno = 0;
    const double r = std::exp(x);
    if (errno == ERANGE)
    {
        /* Overflow keeps its +inf result; see Power. */
        SetError(r == 0.0 ? NIM_ERR_UNDERFLOW : NIM_ERR_OVERFLOW);
    }
    return r;
}

inline double requireFinite(double v)
{
    if (std::isnan(v))
    {
        Throw(NIM_ERR_INVALID_ARGUMENT);
    }
    return v;
}

/* ---------------------------------------------------- shared math */

unsigned long long gcd(unsigned long long a, unsigned long long b) noexcept;
bool isPrime(unsigned long long n);

/* ---- core functions (throwing) ---- */

/* arithmetic */
double Add(double a, double b);
double Subtract(double a, double b);
double Multiply(double a, double b);
double Divide(double a, double b);
double Modulo(double a, double b);
double Abs(double x);
double Negate(double x);
double Reciprocal(double x);
double Minimum(double a, double b);
double Maximum(double a, double b);
double Clamp(double x, double lo, double hi);
double Sign(double x);
double Remainder(double a, double b);

/* powers */
double Power(double base, double exponent);
double SquareRoot(double x);
double CubeRoot(double x);
double NthRoot(double x, double n);
double Square(double x);
double Cube(double x);
double Exp(double x);

/* trigonometry */
double Sin(double x);
double Cos(double x);
double Tan(double x);
double Cot(double x);
double Sec(double x);
double Csc(double x);
double ArcSin(double x);
double ArcCos(double x);
double ArcTan(double x);
double ArcCot(double x);
double ArcSec(double x);
double ArcCsc(double x);
double ArcTan2(double y, double x);

/* hyperbolic */
double Sinh(double x);
double Cosh(double x);
double Tanh(double x);
double Coth(double x);
double Sech(double x);
double Csch(double x);
double Asinh(double x);
double Acosh(double x);
double Atanh(double x);
double Acoth(double x);
double Asech(double x);
double Acsch(double x);

/* logarithms */
double Log(double x);
double Log10(double x);
double Log2(double x);
double LogBase(double x, double base);
double Exp10(double x);
double Exp2(double x);
double Log1p(double x);
double Expm1(double x);

/* combinatorics */
double Factorial(unsigned int n);
double DoubleFactorial(unsigned int n);
double Permutations(unsigned int n, unsigned int k);
double Combinations(unsigned int n, unsigned int k);
double Binomial(unsigned int n, unsigned int k);
double Gcd(unsigned long long a, unsigned long long b);
double Lcm(unsigned long long a, unsigned long long b);
double Fibonacci(unsigned int n);
double IntPow(long long base, unsigned int exponent);

/* number theory */
int IsPrime(unsigned long long n);
unsigned int PrimeFactors(unsigned long long n, unsigned long long* out,
                          unsigned int capacity);
unsigned long long NextPrime(unsigned long long n);
unsigned long long PreviousPrime(unsigned long long n);
int IsDivisible(unsigned long long a, unsigned long long b);
unsigned long long ModPow(unsigned long long base, unsigned long long exponent,
                          unsigned long long modulus);
unsigned long long ModInverse(unsigned long long a, unsigned long long modulus);
unsigned long long Totient(unsigned long long n);

/* rounding and conversion */
double Floor(double x);
double Ceil(double x);
double Round(double x);
double Truncate(double x);
double FractionalPart(double x);
double DegreesToDms(double degrees, int* minutes, double* seconds);
double DmsToDegrees(double degrees, int minutes, double seconds);

/* statistics */
double Mean(std::span<const double> values);
double Median(std::span<const double> values);
double Mode(std::span<const double> values);
double Variance(std::span<const double> values);
double StdDev(std::span<const double> values);
double PopulationVariance(std::span<const double> values);
double SampleVariance(std::span<const double> values);
double Sum(std::span<const double> values);
double Product(std::span<const double> values);
double ArrayMin(std::span<const double> values);
double ArrayMax(std::span<const double> values);

/* special functions */
double Gamma(double x);
double LogGamma(double x);
double Erf(double x);
double Erfc(double x);
double ErfInv(double p);
double BesselJ(int order, double x);
double Hypot(double a, double b);

/* extended special functions */
double Beta(double a, double b);
double LogBeta(double a, double b);
double IncompleteGamma(double a, double x);          /* lower regularised P(a,x) */
double IncompleteGammaUpper(double a, double x);     /* upper regularised Q(a,x) */
double IncompleteBeta(double a, double b, double x); /* regularised I_x(a,b) */
double LegendreP(int n, double x);
double SphericalBesselJ(int n, double x);
double SphericalBesselY(int n, double x);

/* statistical distributions */
double NormCDF(double x);
double NormInv(double p);
double NormPDF(double x);
double ChiSquareCDF(double x, double dof);
double ChiSquareInv(double p, double dof);
double TCDF(double t, double dof);
double TInv(double p, double dof);
double FCDF(double x, double d1, double d2);
double FInv(double p, double d1, double d2);

/* misc */
double Sinc(double x);
double SumOfSquares(std::span<const double> values);
double DotProduct(std::span<const double> a, std::span<const double> b);
double MeanAbsoluteDeviation(std::span<const double> values);

/* expression evaluator: full calculator grammar, throws on error */
double Evaluate(const char* expression);

/* complex */
NimComplex ComplexAdd(NimComplex a, NimComplex b);
NimComplex ComplexSub(NimComplex a, NimComplex b);
NimComplex ComplexMul(NimComplex a, NimComplex b);
NimComplex ComplexDiv(NimComplex a, NimComplex b);
double ComplexAbs(NimComplex a);
double ComplexArg(NimComplex a);

/* constants and module state */
double GetConstant(int constantId);
double DegreesToRadians(double x);
double RadiansToDegrees(double x);

} // namespace nim

inline const char* nim::Exception::what() const noexcept
{
    return nim::ErrorText(code_);
}