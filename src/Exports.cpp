/* extern "C" ABI boundary. Each export is a trampoline into the C++ core and
 * converts any thrown exception into an error code plus a sentinel value, so no
 * exception ever crosses the module boundary. This is the only file whose
 * symbols are visible to GetProcAddress. */

#include "NimMath.h"
#include "NimMathInternal.h"

namespace
{

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

/* Unary double -> double. */
template <double (*Fn)(double)>
double unary(double x) noexcept
{
    return nim::AbiCall([&] { return nim::requireFinite(Fn(x)); }, kNaN);
}

template <double (*Fn)(double, double)>
double binary(double a, double b) noexcept
{
    return nim::AbiCall([&] { return Fn(a, b); }, kNaN);
}

template <double (*Fn)(std::span<const double>)>
double aggregate(const double* values, unsigned int count) noexcept
{
    return nim::AbiCall([&] { return Fn(std::span<const double>(values, count)); },
                        kNaN);
}

} // namespace

extern "C"
{

/* -------------------------------------------------------------- errors */

NIM_API NimErrorCode NIM_CALL NimMath_GetLastErrorCode(void)
{
    return nim::LastError();
}

NIM_API const char* NIM_CALL NimMath_GetLastErrorMessage(void)
{
    return nim::ErrorText(nim::LastError());
}

NIM_API void NIM_CALL NimMath_ClearLastError(void)
{
    nim::Fresh();
}

/* ----------------------------------------------------------- constants */

NIM_API double NIM_CALL NimMath_GetConstant(int constantId)
{
    return nim::AbiCall([&] { return nim::GetConstant(constantId); }, kNaN);
}

/* ---------------------------------------------------------- angle mode */

NIM_API int NIM_CALL NimMath_SetAngleMode(int mode)
{
    return nim::AbiCall([&]() -> int {
        nim::Require(nim::IsValidAngleMode(mode), NIM_ERR_INVALID_ANGLE_MODE);
        nim::AngleModeRef().store(mode, std::memory_order_relaxed);
        return 0;
    }, static_cast<int>(NIM_ERR_INVALID_ANGLE_MODE));
}

NIM_API int NIM_CALL NimMath_GetAngleMode(void)
{
    return nim::AngleModeRef().load(std::memory_order_relaxed);
}

/* ---------------------------------------------------- basic arithmetic */

NIM_API double NIM_CALL Add(double a, double b)      { return binary<nim::Add>(a, b); }
NIM_API double NIM_CALL Subtract(double a, double b) { return binary<nim::Subtract>(a, b); }
NIM_API double NIM_CALL Multiply(double a, double b) { return binary<nim::Multiply>(a, b); }
NIM_API double NIM_CALL Divide(double a, double b)   { return binary<nim::Divide>(a, b); }
NIM_API double NIM_CALL Modulo(double a, double b)   { return binary<nim::Modulo>(a, b); }
NIM_API double NIM_CALL Abs(double x)                { return unary<nim::Abs>(x); }
NIM_API double NIM_CALL Negate(double x)             { return unary<nim::Negate>(x); }
NIM_API double NIM_CALL Reciprocal(double x)         { return unary<nim::Reciprocal>(x); }
NIM_API double NIM_CALL Minimum(double a, double b)  { return binary<nim::Minimum>(a, b); }
NIM_API double NIM_CALL Maximum(double a, double b)  { return binary<nim::Maximum>(a, b); }
NIM_API double NIM_CALL Sign(double x)               { return unary<nim::Sign>(x); }
NIM_API double NIM_CALL Remainder(double a, double b) { return binary<nim::Remainder>(a, b); }

NIM_API double NIM_CALL Clamp(double x, double lo, double hi)
{
    return nim::AbiCall([&] { return nim::Clamp(x, lo, hi); }, kNaN);
}

/* ---------------------------------------------------- powers and roots */

NIM_API double NIM_CALL Power(double base, double exponent) { return binary<nim::Power>(base, exponent); }
NIM_API double NIM_CALL SquareRoot(double x)                { return unary<nim::SquareRoot>(x); }
NIM_API double NIM_CALL CubeRoot(double x)                  { return unary<nim::CubeRoot>(x); }
NIM_API double NIM_CALL Square(double x)                    { return unary<nim::Square>(x); }
NIM_API double NIM_CALL Cube(double x)                      { return unary<nim::Cube>(x); }
NIM_API double NIM_CALL Exp(double x)                       { return unary<nim::Exp>(x); }

NIM_API double NIM_CALL NthRoot(double x, double n) { return binary<nim::NthRoot>(x, n); }

/* -------------------------------------------------------- trigonometry */

NIM_API double NIM_CALL Sin(double x) { return unary<nim::Sin>(x); }
NIM_API double NIM_CALL Cos(double x) { return unary<nim::Cos>(x); }
NIM_API double NIM_CALL Tan(double x) { return unary<nim::Tan>(x); }
NIM_API double NIM_CALL Cot(double x) { return unary<nim::Cot>(x); }
NIM_API double NIM_CALL Sec(double x) { return unary<nim::Sec>(x); }
NIM_API double NIM_CALL Csc(double x) { return unary<nim::Csc>(x); }
NIM_API double NIM_CALL ArcSin(double x) { return unary<nim::ArcSin>(x); }
NIM_API double NIM_CALL ArcCos(double x) { return unary<nim::ArcCos>(x); }
NIM_API double NIM_CALL ArcTan(double x) { return unary<nim::ArcTan>(x); }
NIM_API double NIM_CALL ArcCot(double x) { return unary<nim::ArcCot>(x); }
NIM_API double NIM_CALL ArcSec(double x) { return unary<nim::ArcSec>(x); }
NIM_API double NIM_CALL ArcCsc(double x) { return unary<nim::ArcCsc>(x); }

NIM_API double NIM_CALL ArcTan2(double y, double x) { return binary<nim::ArcTan2>(y, x); }

/* ---------------------------------------------------------- hyperbolic */

NIM_API double NIM_CALL Sinh(double x) { return unary<nim::Sinh>(x); }
NIM_API double NIM_CALL Cosh(double x) { return unary<nim::Cosh>(x); }
NIM_API double NIM_CALL Tanh(double x) { return unary<nim::Tanh>(x); }
NIM_API double NIM_CALL Coth(double x) { return unary<nim::Coth>(x); }
NIM_API double NIM_CALL Sech(double x) { return unary<nim::Sech>(x); }
NIM_API double NIM_CALL Csch(double x) { return unary<nim::Csch>(x); }
NIM_API double NIM_CALL Asinh(double x) { return unary<nim::Asinh>(x); }
NIM_API double NIM_CALL Acosh(double x) { return unary<nim::Acosh>(x); }
NIM_API double NIM_CALL Atanh(double x) { return unary<nim::Atanh>(x); }
NIM_API double NIM_CALL Acoth(double x) { return unary<nim::Acoth>(x); }
NIM_API double NIM_CALL Asech(double x) { return unary<nim::Asech>(x); }
NIM_API double NIM_CALL Acsch(double x) { return unary<nim::Acsch>(x); }

/* --------------------------------------------- logarithms and exponentials */

NIM_API double NIM_CALL Log(double x)     { return unary<nim::Log>(x); }
NIM_API double NIM_CALL Log10(double x)   { return unary<nim::Log10>(x); }
NIM_API double NIM_CALL Log2(double x)    { return unary<nim::Log2>(x); }
NIM_API double NIM_CALL Exp10(double x)   { return unary<nim::Exp10>(x); }
NIM_API double NIM_CALL Exp2(double x)    { return unary<nim::Exp2>(x); }
NIM_API double NIM_CALL Log1p(double x)   { return unary<nim::Log1p>(x); }
NIM_API double NIM_CALL Expm1(double x)   { return unary<nim::Expm1>(x); }

NIM_API double NIM_CALL LogBase(double x, double base) { return binary<nim::LogBase>(x, base); }

/* ---------------------------------------- factorials and combinatorics */

NIM_API double NIM_CALL Factorial(unsigned int n)
{
    return nim::AbiCall([&] { return nim::Factorial(n); }, kNaN);
}

NIM_API double NIM_CALL DoubleFactorial(unsigned int n)
{
    return nim::AbiCall([&] { return nim::DoubleFactorial(n); }, kNaN);
}

NIM_API double NIM_CALL Permutations(unsigned int n, unsigned int k)
{
    return nim::AbiCall([&] { return nim::Permutations(n, k); }, kNaN);
}

NIM_API double NIM_CALL Combinations(unsigned int n, unsigned int k)
{
    return nim::AbiCall([&] { return nim::Combinations(n, k); }, kNaN);
}

NIM_API double NIM_CALL Binomial(unsigned int n, unsigned int k)
{
    return nim::AbiCall([&] { return nim::Binomial(n, k); }, kNaN);
}

NIM_API double NIM_CALL Gcd(unsigned long long a, unsigned long long b)
{
    return nim::AbiCall([&] { return nim::Gcd(a, b); }, kNaN);
}

NIM_API double NIM_CALL Lcm(unsigned long long a, unsigned long long b)
{
    return nim::AbiCall([&] { return nim::Lcm(a, b); }, kNaN);
}

NIM_API double NIM_CALL Fibonacci(unsigned int n)
{
    return nim::AbiCall([&] { return nim::Fibonacci(n); }, kNaN);
}

NIM_API double NIM_CALL IntPow(long long base, unsigned int exponent)
{
    return nim::AbiCall([&] { return nim::IntPow(base, exponent); }, kNaN);
}

/* ------------------------------------------------------- number theory */

NIM_API int NIM_CALL IsPrime(unsigned long long n)
{
    return nim::AbiCall([&] { return nim::IsPrime(n); }, 0);
}

NIM_API unsigned int NIM_CALL PrimeFactors(unsigned long long n,
                                           unsigned long long* out,
                                           unsigned int capacity)
{
    return nim::AbiCall(
        [&] { return nim::PrimeFactors(n, out, capacity); }, 0u);
}

NIM_API unsigned long long NIM_CALL NextPrime(unsigned long long n)
{
    return nim::AbiCall([&] { return nim::NextPrime(n); }, 0ull);
}

NIM_API unsigned long long NIM_CALL PreviousPrime(unsigned long long n)
{
    return nim::AbiCall([&] { return nim::PreviousPrime(n); }, 0ull);
}

NIM_API int NIM_CALL IsDivisible(unsigned long long a, unsigned long long b)
{
    return nim::AbiCall([&] { return nim::IsDivisible(a, b); }, -1);
}

NIM_API unsigned long long NIM_CALL ModPow(unsigned long long base,
                                           unsigned long long exponent,
                                           unsigned long long modulus)
{
    return nim::AbiCall([&] { return nim::ModPow(base, exponent, modulus); }, 0ull);
}

NIM_API unsigned long long NIM_CALL ModInverse(unsigned long long a,
                                               unsigned long long modulus)
{
    return nim::AbiCall([&] { return nim::ModInverse(a, modulus); }, 0ull);
}

NIM_API unsigned long long NIM_CALL Totient(unsigned long long n)
{
    return nim::AbiCall([&] { return nim::Totient(n); }, 0ull);
}

/* ------------------------------------------------------------ rounding */

NIM_API double NIM_CALL Floor(double x)          { return unary<nim::Floor>(x); }
NIM_API double NIM_CALL Ceil(double x)           { return unary<nim::Ceil>(x); }
NIM_API double NIM_CALL Round(double x)          { return unary<nim::Round>(x); }
NIM_API double NIM_CALL Truncate(double x)       { return unary<nim::Truncate>(x); }
NIM_API double NIM_CALL FractionalPart(double x) { return unary<nim::FractionalPart>(x); }
NIM_API double NIM_CALL RadiansToDegrees(double x) { return unary<nim::RadiansToDegrees>(x); }
NIM_API double NIM_CALL DegreesToRadians(double x) { return unary<nim::DegreesToRadians>(x); }

NIM_API double NIM_CALL DegreesToDms(double degrees, int* minutes, double* seconds)
{
    return nim::AbiCall([&] { return nim::DegreesToDms(degrees, minutes, seconds); },
                        kNaN);
}

NIM_API double NIM_CALL DmsToDegrees(double degrees, int minutes, double seconds)
{
    return nim::AbiCall([&] { return nim::DmsToDegrees(degrees, minutes, seconds); },
                        kNaN);
}

/* ---------------------------------------------------------- statistics */

NIM_API double NIM_CALL Mean(const double* values, unsigned int count)
{
    return aggregate<nim::Mean>(values, count);
}

NIM_API double NIM_CALL Median(const double* values, unsigned int count)
{
    return aggregate<nim::Median>(values, count);
}

NIM_API double NIM_CALL Mode(const double* values, unsigned int count)
{
    return aggregate<nim::Mode>(values, count);
}

NIM_API double NIM_CALL Variance(const double* values, unsigned int count)
{
    return aggregate<nim::Variance>(values, count);
}

NIM_API double NIM_CALL StdDev(const double* values, unsigned int count)
{
    return aggregate<nim::StdDev>(values, count);
}

NIM_API double NIM_CALL PopulationVariance(const double* values, unsigned int count)
{
    return aggregate<nim::PopulationVariance>(values, count);
}

NIM_API double NIM_CALL SampleVariance(const double* values, unsigned int count)
{
    return aggregate<nim::SampleVariance>(values, count);
}

NIM_API double NIM_CALL Sum(const double* values, unsigned int count)
{
    return aggregate<nim::Sum>(values, count);
}

NIM_API double NIM_CALL Product(const double* values, unsigned int count)
{
    return aggregate<nim::Product>(values, count);
}

NIM_API double NIM_CALL ArrayMin(const double* values, unsigned int count)
{
    return aggregate<nim::ArrayMin>(values, count);
}

NIM_API double NIM_CALL ArrayMax(const double* values, unsigned int count)
{
    return aggregate<nim::ArrayMax>(values, count);
}

/* --------------------------------------------------- special functions */

NIM_API double NIM_CALL Gamma(double x)    { return unary<nim::Gamma>(x); }
NIM_API double NIM_CALL LogGamma(double x) { return unary<nim::LogGamma>(x); }
NIM_API double NIM_CALL Erf(double x)      { return unary<nim::Erf>(x); }
NIM_API double NIM_CALL Erfc(double x)     { return unary<nim::Erfc>(x); }
NIM_API double NIM_CALL ErfInv(double p)   { return unary<nim::ErfInv>(p); }
NIM_API double NIM_CALL Hypot(double a, double b) { return binary<nim::Hypot>(a, b); }

NIM_API double NIM_CALL BesselJ(int order, double x)
{
    return nim::AbiCall([&] { return nim::BesselJ(order, x); }, kNaN);
}

/* ------------------------------------------ extended special functions */

NIM_API double NIM_CALL Beta(double a, double b) { return binary<nim::Beta>(a, b); }
NIM_API double NIM_CALL LogBeta(double a, double b) { return binary<nim::LogBeta>(a, b); }

NIM_API double NIM_CALL IncompleteGamma(double a, double x)
{
    return binary<nim::IncompleteGamma>(a, x);
}
NIM_API double NIM_CALL IncompleteGammaUpper(double a, double x)
{
    return binary<nim::IncompleteGammaUpper>(a, x);
}

NIM_API double NIM_CALL IncompleteBeta(double a, double b, double x)
{
    return nim::AbiCall([&] { return nim::IncompleteBeta(a, b, x); }, kNaN);
}

NIM_API double NIM_CALL LegendreP(int n, double x)
{
    return nim::AbiCall([&] { return nim::LegendreP(n, x); }, kNaN);
}
NIM_API double NIM_CALL SphericalBesselJ(int n, double x)
{
    return nim::AbiCall([&] { return nim::SphericalBesselJ(n, x); }, kNaN);
}
NIM_API double NIM_CALL SphericalBesselY(int n, double x)
{
    return nim::AbiCall([&] { return nim::SphericalBesselY(n, x); }, kNaN);
}

/* ---------------------------------------------------- distributions */

NIM_API double NIM_CALL NormPDF(double x)  { return unary<nim::NormPDF>(x); }
NIM_API double NIM_CALL NormCDF(double x)  { return unary<nim::NormCDF>(x); }
NIM_API double NIM_CALL NormInv(double p)  { return unary<nim::NormInv>(p); }

NIM_API double NIM_CALL ChiSquareCDF(double x, double dof)
{
    return binary<nim::ChiSquareCDF>(x, dof);
}
NIM_API double NIM_CALL ChiSquareInv(double p, double dof)
{
    return binary<nim::ChiSquareInv>(p, dof);
}
NIM_API double NIM_CALL TCDF(double t, double dof)
{
    return binary<nim::TCDF>(t, dof);
}
NIM_API double NIM_CALL TInv(double p, double dof)
{
    return binary<nim::TInv>(p, dof);
}
NIM_API double NIM_CALL FCDF(double x, double d1, double d2)
{
    return nim::AbiCall([&] { return nim::FCDF(x, d1, d2); }, kNaN);
}
NIM_API double NIM_CALL FInv(double p, double d1, double d2)
{
    return nim::AbiCall([&] { return nim::FInv(p, d1, d2); }, kNaN);
}

/* ------------------------------------------------------- misc extras */

NIM_API double NIM_CALL Sinc(double x) { return unary<nim::Sinc>(x); }

NIM_API double NIM_CALL SumOfSquares(const double* values, unsigned int count)
{
    return aggregate<nim::SumOfSquares>(values, count);
}
NIM_API double NIM_CALL MeanAbsoluteDeviation(const double* values, unsigned int count)
{
    return aggregate<nim::MeanAbsoluteDeviation>(values, count);
}

NIM_API double NIM_CALL DotProduct(const double* a, const double* b,
                                   unsigned int count)
{
    return nim::AbiCall(
        [&] { return nim::DotProduct(std::span<const double>(a, count),
                                     std::span<const double>(b, count)); },
        kNaN);
}

/* -------------------------------------------------- expression evaluator */

NIM_API double NIM_CALL NimMath_Evaluate(const char* expression)
{
    return nim::AbiCall([&] { return nim::Evaluate(expression); }, kNaN);
}

/* ------------------------------------------------------------ complex */

NIM_API NimComplex NIM_CALL ComplexAdd(NimComplex a, NimComplex b)
{
    return nim::ComplexAdd(a, b);
}
NIM_API NimComplex NIM_CALL ComplexSub(NimComplex a, NimComplex b)
{
    return nim::ComplexSub(a, b);
}
NIM_API NimComplex NIM_CALL ComplexMul(NimComplex a, NimComplex b)
{
    return nim::ComplexMul(a, b);
}
NIM_API NimComplex NIM_CALL ComplexDiv(NimComplex a, NimComplex b)
{
    return nim::AbiCall([&] { return nim::ComplexDiv(a, b); },
                        NimComplex{ kNaN, kNaN });
}
NIM_API double NIM_CALL ComplexAbs(NimComplex a) { return nim::ComplexAbs(a); }
NIM_API double NIM_CALL ComplexArg(NimComplex a) { return nim::ComplexArg(a); }

} // extern "C"