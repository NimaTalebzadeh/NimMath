#pragma once

/* NimMath -- C++20 client API.
 *
 * Header-only, no link dependency on NimMath.lib: the engine is located with
 * LoadLibraryA and every entry point resolved with GetProcAddress. RAII owns the
 * module handle, so there is no manual FreeLibrary.
 *
 *     auto engine = nim::Engine::make();
 *     if (!engine) { /* NimMath.dll missing *\/ }
 *
 *     std::cout << *engine->sin(30.0) << '\n';
 *     auto bad = engine->sqrt(-1.0);
 *     if (!bad) std::cerr << engine->lastErrorMessage() << '\n';
 *
 * Each math method returns std::optional<double>. A value means success; an
 * empty optional means the engine reported an error, retrievable through
 * lastError(). */

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

#include <memory>
#include <optional>
#include <cstddef>
#include <string>
#include <vector>

#include "NimMathTypes.h"

namespace nim
{

class Engine
{
    /* Owning module handle. Moving transfers the handle and nulls the source, so
     * FreeLibrary runs exactly once and a moved-from engine is safely empty. The
     * resolved function pointers beside it are plain members and move by copy,
     * which is what the defaulted Engine move does. */
    struct ModuleHandle
    {
        HMODULE value = nullptr;

        ModuleHandle() noexcept = default;
        explicit ModuleHandle(HMODULE m) noexcept : value(m) {}

        ModuleHandle(const ModuleHandle&) = delete;
        ModuleHandle& operator=(const ModuleHandle&) = delete;

        ModuleHandle(ModuleHandle&& other) noexcept : value(other.value)
        {
            other.value = nullptr;
        }

        ModuleHandle& operator=(ModuleHandle&& other) noexcept
        {
            if (this != &other)
            {
                reset();
                value = other.value;
                other.value = nullptr;
            }
            return *this;
        }

        ~ModuleHandle() { reset(); }

        void reset() noexcept
        {
            if (value)
            {
                FreeLibrary(value);
                value = nullptr;
            }
        }

        HMODULE get() const noexcept { return value; }
    };

public:
    explicit Engine(const char* dllName = "NimMath.dll") noexcept
        : module_(LoadLibraryA(dllName))
    {
    }

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
    Engine(Engine&&) noexcept = default;
    Engine& operator=(Engine&&) noexcept = default;

    bool loaded() const noexcept { return module_.get() != nullptr; }

    /* Factory: the only way to obtain an Engine. Returns nullopt when the DLL is
     * missing or any required export cannot be resolved. */
    static std::optional<Engine> make(const char* dllName = "NimMath.dll")
    {
        Engine engine(dllName);
        if (!engine.loaded() || !engine.bindAll())
        {
            return std::nullopt;
        }
        return engine;
    }

    /* ---------------------------------------------------------- errors */

    NimErrorCode lastError() const noexcept
    {
        return getLastErrorCode_ ? getLastErrorCode_() : NIM_ERR_INVALID_ARGUMENT;
    }

    std::string lastErrorMessage() const
    {
        if (!getLastErrorMessage_)
        {
            return "engine not loaded";
        }
        const char* text = getLastErrorMessage_();
        return text ? text : "";
    }

    void clearError() noexcept
    {
        if (clearLastError_)
        {
            clearLastError_();
        }
    }

    /* ------------------------------------------------------ angle mode */

    bool setAngleMode(NimAngleMode mode) noexcept
    {
        return setAngleMode_ && setAngleMode_(static_cast<int>(mode)) == 0;
    }

    NimAngleMode angleMode() const noexcept
    {
        return static_cast<NimAngleMode>(getAngleMode_ ? getAngleMode_() : 0);
    }

    /* ------------------------------------------------------ constants */

    std::optional<double> constant(NimConstant c) const noexcept
    {
        return wrap(getConstant_(static_cast<int>(c)));
    }

    /* ----------------------------------------------- scalar functions */

    /* Every math entry point is a plain call plus a success check. */
#define NIM_SCALAR1(method, symbol)                                    \
    std::optional<double> method(double x) const noexcept                    \
    { return scalar1_(symbol##_, x); }

#define NIM_SCALAR2(method, symbol)                                    \
    std::optional<double> method(double a, double b) const noexcept          \
    { return scalar2_(symbol##_, a, b); }

    NIM_SCALAR2(add, add)          NIM_SCALAR2(subtract, subtract)
    NIM_SCALAR2(multiply, multiply) NIM_SCALAR2(divide, divide)
    NIM_SCALAR2(modulo, modulo)     NIM_SCALAR2(remainder, remainder)
    NIM_SCALAR2(minimum, minimum)   NIM_SCALAR2(maximum, maximum)
    NIM_SCALAR2(power, power)       NIM_SCALAR2(nthRoot, nthRoot)
    NIM_SCALAR2(logBase, logBase)   NIM_SCALAR2(arcTan2, arcTan2)
    NIM_SCALAR2(hypot, hypot)

    NIM_SCALAR1(abs, abs)               NIM_SCALAR1(negate, negate)
    NIM_SCALAR1(reciprocal, reciprocal) NIM_SCALAR1(sign, sign)
    NIM_SCALAR1(sqrt, squareRoot)       NIM_SCALAR1(cbrt, cubeRoot)
    NIM_SCALAR1(square, square)         NIM_SCALAR1(cube, cube)
    NIM_SCALAR1(exp, exp)               NIM_SCALAR1(exp2, exp2)
    NIM_SCALAR1(exp10, exp10)           NIM_SCALAR1(expm1, expm1)
    NIM_SCALAR1(ln, log)                NIM_SCALAR1(log10, log10)
    NIM_SCALAR1(log2, log2)             NIM_SCALAR1(log1p, log1p)
    NIM_SCALAR1(sin, sin)               NIM_SCALAR1(cos, cos)
    NIM_SCALAR1(tan, tan)               NIM_SCALAR1(cot, cot)
    NIM_SCALAR1(sec, sec)               NIM_SCALAR1(csc, csc)
    NIM_SCALAR1(asin, arcSin)           NIM_SCALAR1(acos, arcCos)
    NIM_SCALAR1(atan, arcTan)           NIM_SCALAR1(acot, arcCot)
    NIM_SCALAR1(asec, arcSec)           NIM_SCALAR1(acsc, arcCsc)
    NIM_SCALAR1(sinh, sinh)             NIM_SCALAR1(cosh, cosh)
    NIM_SCALAR1(tanh, tanh)             NIM_SCALAR1(coth, coth)
    NIM_SCALAR1(sech, sech)             NIM_SCALAR1(csch, csch)
    NIM_SCALAR1(asinh, asinh)           NIM_SCALAR1(acosh, acosh)
    NIM_SCALAR1(atanh, atanh)           NIM_SCALAR1(acoth, acoth)
    NIM_SCALAR1(asech, asech)           NIM_SCALAR1(acsch, acsch)
    NIM_SCALAR1(floor, floor)           NIM_SCALAR1(ceil, ceil)
    NIM_SCALAR1(round, round)           NIM_SCALAR1(truncate, truncate)
    NIM_SCALAR1(frac, fractionalPart)   NIM_SCALAR1(degToRad, degreesToRadians)
    NIM_SCALAR1(radToDeg, radiansToDegrees)
    NIM_SCALAR1(gamma, gamma)           NIM_SCALAR1(logGamma, logGamma)
    NIM_SCALAR1(erf, erf)               NIM_SCALAR1(erfc, erfc)
    NIM_SCALAR1(erfInv, erfInv)

#undef NIM_SCALAR1
#undef NIM_SCALAR2

    std::optional<double> clamp(double x, double lo, double hi) const noexcept
    {
        return wrap(clamp_(x, lo, hi));
    }

    std::optional<double> besselJ(int order, double x) const noexcept
    {
        return besselJ_ ? wrap(besselJ_(order, x)) : std::nullopt;
    }

    /* ---- extended special functions ---- */

    std::optional<double> beta(double a, double b) const noexcept
    {
        return beta_ ? wrap(beta_(a, b)) : std::nullopt;
    }
    std::optional<double> logBeta(double a, double b) const noexcept
    {
        return logBeta_ ? wrap(logBeta_(a, b)) : std::nullopt;
    }
    std::optional<double> incompleteGamma(double a, double x) const noexcept
    {
        return incompleteGamma_ ? wrap(incompleteGamma_(a, x)) : std::nullopt;
    }
    std::optional<double> incompleteGammaUpper(double a, double x) const noexcept
    {
        return incompleteGammaUpper_ ? wrap(incompleteGammaUpper_(a, x)) : std::nullopt;
    }
    std::optional<double> incompleteBeta(double a, double b, double x) const noexcept
    {
        return incompleteBeta_ ? wrap(incompleteBeta_(a, b, x)) : std::nullopt;
    }
    std::optional<double> legendreP(int n, double x) const noexcept
    {
        return legendreP_ ? wrap(legendreP_(n, x)) : std::nullopt;
    }
    std::optional<double> sphericalBesselJ(int n, double x) const noexcept
    {
        return sphericalBesselJ_ ? wrap(sphericalBesselJ_(n, x)) : std::nullopt;
    }
    std::optional<double> sphericalBesselY(int n, double x) const noexcept
    {
        return sphericalBesselY_ ? wrap(sphericalBesselY_(n, x)) : std::nullopt;
    }

    /* ---- distributions ---- */

    std::optional<double> normPdf(double x) const noexcept { return scalar1_(normPdf_, x); }
    std::optional<double> normCdf(double x) const noexcept { return scalar1_(normCdf_, x); }
    std::optional<double> normInv(double p) const noexcept { return scalar1_(normInv_, p); }
    std::optional<double> chiSquareCdf(double x, double dof) const noexcept { return scalar2_(chiSquareCdf_, x, dof); }
    std::optional<double> chiSquareInv(double p, double dof) const noexcept { return scalar2_(chiSquareInv_, p, dof); }
    std::optional<double> tCdf(double t, double dof) const noexcept { return scalar2_(tCdf_, t, dof); }
    std::optional<double> tInv(double p, double dof) const noexcept { return scalar2_(tInv_, p, dof); }
    std::optional<double> fCdf(double x, double d1, double d2) const noexcept
    {
        return fCdf_ ? wrap(fCdf_(x, d1, d2)) : std::nullopt;
    }
    std::optional<double> fInv(double p, double d1, double d2) const noexcept
    {
        return fInv_ ? wrap(fInv_(p, d1, d2)) : std::nullopt;
    }

    /* ---- misc extras ---- */

    std::optional<double> sinc(double x) const noexcept { return scalar1_(sinc_, x); }
    std::optional<double> sumOfSquares(const std::vector<double>& v) const noexcept { return wrapStat(sumOfSquares_, v); }
    std::optional<double> meanAbsoluteDeviation(const std::vector<double>& v) const noexcept { return wrapStat(meanAbsoluteDeviation_, v); }
    std::optional<double> dotProduct(const std::vector<double>& a, const std::vector<double>& b) const noexcept
    {
        if (!dotProduct_ || a.size() != b.size() || a.empty())
        {
            return std::nullopt;
        }
        return wrap(dotProduct_(a.data(), b.data(), static_cast<unsigned int>(a.size())));
    }

    /* ---- complex ---- */

    NimComplex complexAdd(NimComplex a, NimComplex b) const noexcept { return complexAdd_ ? complexAdd_(a, b) : NimComplex{ 0, 0 }; }
    NimComplex complexSub(NimComplex a, NimComplex b) const noexcept { return complexSub_ ? complexSub_(a, b) : NimComplex{ 0, 0 }; }
    NimComplex complexMul(NimComplex a, NimComplex b) const noexcept { return complexMul_ ? complexMul_(a, b) : NimComplex{ 0, 0 }; }
    std::optional<NimComplex> complexDiv(NimComplex a, NimComplex b) const noexcept
    {
        if (!complexDiv_)
        {
            return std::nullopt;
        }
        const NimComplex r = complexDiv_(a, b);
        return failed() ? std::nullopt : std::optional<NimComplex>(r);
    }
    std::optional<double> complexAbs(NimComplex a) const noexcept { return complexAbs_ ? wrap(complexAbs_(a)) : std::nullopt; }
    std::optional<double> complexArg(NimComplex a) const noexcept { return complexArg_ ? wrap(complexArg_(a)) : std::nullopt; }

    /* ----------------------------------------- integer-valued functions */

    /* Results are doubles on the wire (single sentinel) and converted here. */
    std::optional<unsigned long long> factorial(unsigned int n) const noexcept
    {
        return wrapInteger(factorial_(n));
    }

    std::optional<unsigned long long> doubleFactorial(unsigned int n) const noexcept
    {
        return wrapInteger(doubleFactorial_(n));
    }

    std::optional<unsigned long long> permutations(unsigned int n, unsigned int k) const noexcept
    {
        return wrapInteger(permutations_(n, k));
    }

    std::optional<unsigned long long> combinations(unsigned int n, unsigned int k) const noexcept
    {
        return wrapInteger(combinations_(n, k));
    }

    std::optional<unsigned long long> binomial(unsigned int n, unsigned int k) const noexcept
    {
        return wrapInteger(binomial_(n, k));
    }

    std::optional<unsigned long long> gcd(unsigned long long a, unsigned long long b) const noexcept
    {
        return wrapInteger(gcd_(a, b));
    }

    std::optional<unsigned long long> lcm(unsigned long long a, unsigned long long b) const noexcept
    {
        return wrapInteger(lcm_(a, b));
    }

    std::optional<unsigned long long> fibonacci(unsigned int n) const noexcept
    {
        return wrapInteger(fibonacci_(n));
    }

    std::optional<long long> intPow(long long base, unsigned int exponent) const noexcept
    {
        const auto value = wrapInteger(intPow_(base, exponent));
        return value ? std::optional<long long>(static_cast<long long>(*value))
                     : std::nullopt;
    }

    std::optional<unsigned long long> modPow(unsigned long long b, unsigned long long e,
                                             unsigned long long m) const noexcept
    {
        if (!modPow_)
        {
            return std::nullopt;
        }
        const auto value = modPow_(b, e, m);
        return failed() ? std::nullopt
                        : std::optional<unsigned long long>(value);
    }

    std::optional<unsigned long long> modInverse(unsigned long long a,
                                                 unsigned long long m) const noexcept
    {
        if (!modInverse_)
        {
            return std::nullopt;
        }
        const auto value = modInverse_(a, m);
        return failed() ? std::nullopt
                        : std::optional<unsigned long long>(value);
    }

    std::optional<unsigned long long> totient(unsigned long long n) const noexcept
    {
        if (!totient_)
        {
            return std::nullopt;
        }
        const auto value = totient_(n);
        return failed() ? std::nullopt
                        : std::optional<unsigned long long>(value);
    }

    /* ------------------------------------------------------ predicates */

    /* A known answer only when the engine reported no error. */
    std::optional<bool> isPrime(unsigned long long n) const noexcept
    {
        if (!isPrime_)
        {
            return std::nullopt;
        }
        const int answer = isPrime_(n);
        return failed() ? std::nullopt : std::optional<bool>(answer != 0);
    }

    std::optional<bool> isDivisible(unsigned long long a, unsigned long long b) const noexcept
    {
        if (!isDivisible_)
        {
            return std::nullopt;
        }
        const int answer = isDivisible_(a, b);
        return failed() ? std::nullopt : std::optional<bool>(answer != 0);
    }

    std::optional<unsigned long long> nextPrime(unsigned long long n) const noexcept
    {
        if (!nextPrime_)
        {
            return std::nullopt;
        }
        const auto value = nextPrime_(n);
        return failed() ? std::nullopt
                        : std::optional<unsigned long long>(value);
    }

    std::optional<unsigned long long> previousPrime(unsigned long long n) const noexcept
    {
        if (!previousPrime_)
        {
            return std::nullopt;
        }
        const auto value = previousPrime_(n);
        return failed() ? std::nullopt
                        : std::optional<unsigned long long>(value);
    }

    std::optional<std::vector<unsigned long long>> primeFactors(unsigned long long n) const noexcept
    {
        if (!primeFactors_)
        {
            return std::nullopt;
        }
        std::vector<unsigned long long> factors(16);
        unsigned int count = primeFactors_(n, factors.data(),
                                           static_cast<unsigned int>(factors.size()));
        if (count == 0 || failed())
        {
            factors.resize(32);
            count = primeFactors_(n, factors.data(),
                                  static_cast<unsigned int>(factors.size()));
            if (count == 0 || failed())
            {
                return std::nullopt;
            }
        }
        factors.resize(count);
        return factors;
    }

    /* ------------------------------------------------------ statistics */

    std::optional<double> sum(const std::vector<double>& v) const noexcept { return wrapStat(sum_, v); }
    std::optional<double> product(const std::vector<double>& v) const noexcept { return wrapStat(product_, v); }
    std::optional<double> mean(const std::vector<double>& v) const noexcept { return wrapStat(mean_, v); }
    std::optional<double> median(const std::vector<double>& v) const noexcept { return wrapStat(median_, v); }
    std::optional<double> mode(const std::vector<double>& v) const noexcept { return wrapStat(mode_, v); }
    std::optional<double> variance(const std::vector<double>& v) const noexcept { return wrapStat(variance_, v); }
    std::optional<double> stdDev(const std::vector<double>& v) const noexcept { return wrapStat(stdDev_, v); }
    std::optional<double> populationVariance(const std::vector<double>& v) const noexcept { return wrapStat(populationVariance_, v); }
    std::optional<double> sampleVariance(const std::vector<double>& v) const noexcept { return wrapStat(sampleVariance_, v); }
    std::optional<double> min(const std::vector<double>& v) const noexcept { return wrapStat(arrayMin_, v); }
    std::optional<double> max(const std::vector<double>& v) const noexcept { return wrapStat(arrayMax_, v); }

    /* ------------------------------------------------ dms conversion */

    struct Dms
    {
        int degrees;
        int minutes;
        double seconds;
    };

    std::optional<Dms> degreesToDms(double degrees) const noexcept
    {
        if (!degreesToDms_)
        {
            return std::nullopt;
        }
        int minutes = 0;
        double seconds = 0.0;
        const double whole = degreesToDms_(degrees, &minutes, &seconds);
        if (failed())
        {
            return std::nullopt;
        }
        return Dms{ static_cast<int>(whole), minutes, seconds };
    }

    std::optional<double> dmsToDegrees(const Dms& dms) const noexcept
    {
        if (!dmsToDegrees_)
        {
            return std::nullopt;
        }
        return wrap(dmsToDegrees_(static_cast<double>(dms.degrees), dms.minutes,
                                  dms.seconds));
    }

private:
    /* Bind every export; false if any is missing. */
    bool bindAll();

    bool failed() const noexcept
    {
        return getLastErrorCode_ && getLastErrorCode_() != NIM_OK;
    }

    /* Overflow and underflow carry a meaningful finite/infinite value (+inf or
     * a rounded zero); they are reported through lastError() but do not discard
     * the result. Every other code is a hard failure with no usable value. */
    static bool isResultless(NimErrorCode code) noexcept
    {
        return code != NIM_OK && code != NIM_ERR_OVERFLOW &&
               code != NIM_ERR_UNDERFLOW;
    }

    std::optional<double> wrap(double value) const noexcept
    {
        return isResultless(lastError()) ? std::nullopt
                                         : std::optional<double>(value);
    }

    std::optional<unsigned long long> wrapInteger(double value) const noexcept
    {
        if (failed() || !(value >= 0.0) || value > 1.8e19)
        {
            return std::nullopt;
        }
        return static_cast<unsigned long long>(value);
    }

    std::optional<double> scalar1_(double(NIM_CALL* fn)(double), double x) const noexcept
    {
        return fn ? wrap(fn(x)) : std::nullopt;
    }

    std::optional<double> scalar2_(double(NIM_CALL* fn)(double, double),
                                   double a, double b) const noexcept
    {
        return fn ? wrap(fn(a, b)) : std::nullopt;
    }

    std::optional<double> wrapStat(double(NIM_CALL* fn)(const double*, unsigned int),
                                   const std::vector<double>& v) const noexcept
    {
        if (!fn || v.empty())
        {
            return std::nullopt;
        }
        return wrap(fn(v.data(), static_cast<unsigned int>(v.size())));
    }

    ModuleHandle module_;

    /* error */
    NimErrorCode(NIM_CALL* getLastErrorCode_)() = nullptr;
    const char*(NIM_CALL* getLastErrorMessage_)() = nullptr;
    void(NIM_CALL* clearLastError_)() = nullptr;

    /* angle mode */
    int(NIM_CALL* setAngleMode_)(int) = nullptr;
    int(NIM_CALL* getAngleMode_)() = nullptr;

    /* constants */
    double(NIM_CALL* getConstant_)(int) = nullptr;

#define NIM_PTR1(name) double(NIM_CALL* name##_)(double) = nullptr
#define NIM_PTR2(name) double(NIM_CALL* name##_)(double, double) = nullptr

    NIM_PTR2(add); NIM_PTR2(subtract); NIM_PTR2(multiply); NIM_PTR2(divide);
    NIM_PTR2(modulo); NIM_PTR2(remainder); NIM_PTR2(minimum); NIM_PTR2(maximum);
    NIM_PTR2(power); NIM_PTR2(nthRoot); NIM_PTR2(logBase); NIM_PTR2(arcTan2);
    NIM_PTR2(hypot);

    NIM_PTR1(abs); NIM_PTR1(negate); NIM_PTR1(reciprocal); NIM_PTR1(sign);
    NIM_PTR1(squareRoot); NIM_PTR1(cubeRoot); NIM_PTR1(square); NIM_PTR1(cube);
    NIM_PTR1(exp); NIM_PTR1(exp2); NIM_PTR1(exp10); NIM_PTR1(expm1);
    NIM_PTR1(log); NIM_PTR1(log10); NIM_PTR1(log2); NIM_PTR1(log1p);
    NIM_PTR1(sin); NIM_PTR1(cos); NIM_PTR1(tan); NIM_PTR1(cot);
    NIM_PTR1(sec); NIM_PTR1(csc);
    NIM_PTR1(arcSin); NIM_PTR1(arcCos); NIM_PTR1(arcTan); NIM_PTR1(arcCot);
    NIM_PTR1(arcSec); NIM_PTR1(arcCsc);
    NIM_PTR1(sinh); NIM_PTR1(cosh); NIM_PTR1(tanh); NIM_PTR1(coth);
    NIM_PTR1(sech); NIM_PTR1(csch);
    NIM_PTR1(asinh); NIM_PTR1(acosh); NIM_PTR1(atanh); NIM_PTR1(acoth);
    NIM_PTR1(asech); NIM_PTR1(acsch);
    NIM_PTR1(floor); NIM_PTR1(ceil); NIM_PTR1(round); NIM_PTR1(truncate);
    NIM_PTR1(fractionalPart); NIM_PTR1(degreesToRadians); NIM_PTR1(radiansToDegrees);
    NIM_PTR1(gamma); NIM_PTR1(logGamma); NIM_PTR1(erf); NIM_PTR1(erfc);
    NIM_PTR1(erfInv);

#undef NIM_PTR1
#undef NIM_PTR2

    double(NIM_CALL* clamp_)(double, double, double) = nullptr;
    double(NIM_CALL* besselJ_)(int, double) = nullptr;

    /* extended special functions */
    double(NIM_CALL* beta_)(double, double) = nullptr;
    double(NIM_CALL* logBeta_)(double, double) = nullptr;
    double(NIM_CALL* incompleteGamma_)(double, double) = nullptr;
    double(NIM_CALL* incompleteGammaUpper_)(double, double) = nullptr;
    double(NIM_CALL* incompleteBeta_)(double, double, double) = nullptr;
    double(NIM_CALL* legendreP_)(int, double) = nullptr;
    double(NIM_CALL* sphericalBesselJ_)(int, double) = nullptr;
    double(NIM_CALL* sphericalBesselY_)(int, double) = nullptr;

    /* distributions */
    double(NIM_CALL* normPdf_)(double) = nullptr;
    double(NIM_CALL* normCdf_)(double) = nullptr;
    double(NIM_CALL* normInv_)(double) = nullptr;
    double(NIM_CALL* chiSquareCdf_)(double, double) = nullptr;
    double(NIM_CALL* chiSquareInv_)(double, double) = nullptr;
    double(NIM_CALL* tCdf_)(double, double) = nullptr;
    double(NIM_CALL* tInv_)(double, double) = nullptr;
    double(NIM_CALL* fCdf_)(double, double, double) = nullptr;
    double(NIM_CALL* fInv_)(double, double, double) = nullptr;

    /* misc + complex */
    double(NIM_CALL* sinc_)(double) = nullptr;
    double(NIM_CALL* sumOfSquares_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* meanAbsoluteDeviation_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* dotProduct_)(const double*, const double*, unsigned int) = nullptr;
    NimComplex(NIM_CALL* complexAdd_)(NimComplex, NimComplex) = nullptr;
    NimComplex(NIM_CALL* complexSub_)(NimComplex, NimComplex) = nullptr;
    NimComplex(NIM_CALL* complexMul_)(NimComplex, NimComplex) = nullptr;
    NimComplex(NIM_CALL* complexDiv_)(NimComplex, NimComplex) = nullptr;
    double(NIM_CALL* complexAbs_)(NimComplex) = nullptr;
    double(NIM_CALL* complexArg_)(NimComplex) = nullptr;

    /* integer-valued */
    double(NIM_CALL* factorial_)(unsigned int) = nullptr;
    double(NIM_CALL* doubleFactorial_)(unsigned int) = nullptr;
    double(NIM_CALL* permutations_)(unsigned int, unsigned int) = nullptr;
    double(NIM_CALL* combinations_)(unsigned int, unsigned int) = nullptr;
    double(NIM_CALL* binomial_)(unsigned int, unsigned int) = nullptr;
    double(NIM_CALL* gcd_)(unsigned long long, unsigned long long) = nullptr;
    double(NIM_CALL* lcm_)(unsigned long long, unsigned long long) = nullptr;
    double(NIM_CALL* fibonacci_)(unsigned int) = nullptr;
    double(NIM_CALL* intPow_)(long long, unsigned int) = nullptr;

    unsigned long long(NIM_CALL* modPow_)(unsigned long long, unsigned long long,
                                          unsigned long long) = nullptr;
    unsigned long long(NIM_CALL* modInverse_)(unsigned long long,
                                              unsigned long long) = nullptr;
    unsigned long long(NIM_CALL* totient_)(unsigned long long) = nullptr;

    int(NIM_CALL* isPrime_)(unsigned long long) = nullptr;
    int(NIM_CALL* isDivisible_)(unsigned long long, unsigned long long) = nullptr;
    unsigned long long(NIM_CALL* nextPrime_)(unsigned long long) = nullptr;
    unsigned long long(NIM_CALL* previousPrime_)(unsigned long long) = nullptr;
    unsigned int(NIM_CALL* primeFactors_)(unsigned long long, unsigned long long*,
                                          unsigned int) = nullptr;

    /* statistics */
    double(NIM_CALL* sum_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* product_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* mean_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* median_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* mode_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* variance_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* stdDev_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* populationVariance_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* sampleVariance_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* arrayMin_)(const double*, unsigned int) = nullptr;
    double(NIM_CALL* arrayMax_)(const double*, unsigned int) = nullptr;

    /* conversions */
    double(NIM_CALL* degreesToDms_)(double, int*, double*) = nullptr;
    double(NIM_CALL* dmsToDegrees_)(double, int, double) = nullptr;

    /* one-shot binding helper */
    bool requireModule() const noexcept { return module_.get() != nullptr; }
};

/* Binding table. Every entry is a REQUIRED export: a missing symbol makes the
 * engine unusable, which correctly fails make(). */
inline bool Engine::bindAll()
{
    if (!requireModule())
    {
        return false;
    }

#define BIND(field, symbol) \
    field = reinterpret_cast<decltype(field)>(                        \
        GetProcAddress(module_.get(), symbol));                             \
    if (!(field)) return false

    BIND(getLastErrorCode_, "NimMath_GetLastErrorCode");
    BIND(getLastErrorMessage_, "NimMath_GetLastErrorMessage");
    BIND(clearLastError_, "NimMath_ClearLastError");
    BIND(setAngleMode_, "NimMath_SetAngleMode");
    BIND(getAngleMode_, "NimMath_GetAngleMode");
    BIND(getConstant_, "NimMath_GetConstant");

    BIND(add_, "Add");               BIND(subtract_, "Subtract");
    BIND(multiply_, "Multiply");     BIND(divide_, "Divide");
    BIND(modulo_, "Modulo");         BIND(remainder_, "Remainder");
    BIND(minimum_, "Minimum");       BIND(maximum_, "Maximum");
    BIND(clamp_, "Clamp");           BIND(abs_, "Abs");
    BIND(negate_, "Negate");         BIND(reciprocal_, "Reciprocal");
    BIND(sign_, "Sign");

    BIND(power_, "Power");           BIND(squareRoot_, "SquareRoot");
    BIND(cubeRoot_, "CubeRoot");     BIND(nthRoot_, "NthRoot");
    BIND(square_, "Square");         BIND(cube_, "Cube");
    BIND(exp_, "Exp");               BIND(exp2_, "Exp2");
    BIND(exp10_, "Exp10");           BIND(expm1_, "Expm1");

    BIND(log_, "Log");               BIND(log10_, "Log10");
    BIND(log2_, "Log2");             BIND(logBase_, "LogBase");
    BIND(log1p_, "Log1p");

    BIND(sin_, "Sin");               BIND(cos_, "Cos");
    BIND(tan_, "Tan");               BIND(cot_, "Cot");
    BIND(sec_, "Sec");               BIND(csc_, "Csc");
    BIND(arcSin_, "ArcSin");         BIND(arcCos_, "ArcCos");
    BIND(arcTan_, "ArcTan");         BIND(arcCot_, "ArcCot");
    BIND(arcSec_, "ArcSec");         BIND(arcCsc_, "ArcCsc");
    BIND(arcTan2_, "ArcTan2");

    BIND(sinh_, "Sinh");             BIND(cosh_, "Cosh");
    BIND(tanh_, "Tanh");             BIND(coth_, "Coth");
    BIND(sech_, "Sech");             BIND(csch_, "Csch");
    BIND(asinh_, "Asinh");           BIND(acosh_, "Acosh");
    BIND(atanh_, "Atanh");           BIND(acoth_, "Acoth");
    BIND(asech_, "Asech");           BIND(acsch_, "Acsch");

    BIND(factorial_, "Factorial");   BIND(doubleFactorial_, "DoubleFactorial");
    BIND(permutations_, "Permutations");
    BIND(combinations_, "Combinations");
    BIND(binomial_, "Binomial");
    BIND(gcd_, "Gcd");               BIND(lcm_, "Lcm");
    BIND(fibonacci_, "Fibonacci");   BIND(intPow_, "IntPow");

    BIND(isPrime_, "IsPrime");       BIND(primeFactors_, "PrimeFactors");
    BIND(nextPrime_, "NextPrime");   BIND(previousPrime_, "PreviousPrime");
    BIND(isDivisible_, "IsDivisible");
    BIND(modPow_, "ModPow");         BIND(modInverse_, "ModInverse");
    BIND(totient_, "Totient");

    BIND(floor_, "Floor");           BIND(ceil_, "Ceil");
    BIND(round_, "Round");           BIND(truncate_, "Truncate");
    BIND(fractionalPart_, "FractionalPart");
    BIND(degreesToRadians_, "DegreesToRadians");
    BIND(radiansToDegrees_, "RadiansToDegrees");
    BIND(degreesToDms_, "DegreesToDms");
    BIND(dmsToDegrees_, "DmsToDegrees");

    BIND(sum_, "Sum");               BIND(product_, "Product");
    BIND(mean_, "Mean");             BIND(median_, "Median");
    BIND(mode_, "Mode");             BIND(variance_, "Variance");
    BIND(stdDev_, "StdDev");
    BIND(populationVariance_, "PopulationVariance");
    BIND(sampleVariance_, "SampleVariance");
    BIND(arrayMin_, "ArrayMin");     BIND(arrayMax_, "ArrayMax");

    BIND(gamma_, "Gamma");           BIND(logGamma_, "LogGamma");
    BIND(erf_, "Erf");               BIND(erfc_, "Erfc");
    BIND(erfInv_, "ErfInv");         BIND(hypot_, "Hypot");
    BIND(besselJ_, "BesselJ");

    BIND(beta_, "Beta");             BIND(logBeta_, "LogBeta");
    BIND(incompleteGamma_, "IncompleteGamma");
    BIND(incompleteGammaUpper_, "IncompleteGammaUpper");
    BIND(incompleteBeta_, "IncompleteBeta");
    BIND(legendreP_, "LegendreP");
    BIND(sphericalBesselJ_, "SphericalBesselJ");
    BIND(sphericalBesselY_, "SphericalBesselY");

    BIND(normPdf_, "NormPDF");       BIND(normCdf_, "NormCDF");
    BIND(normInv_, "NormInv");
    BIND(chiSquareCdf_, "ChiSquareCDF");
    BIND(chiSquareInv_, "ChiSquareInv");
    BIND(tCdf_, "TCDF");             BIND(tInv_, "TInv");
    BIND(fCdf_, "FCDF");             BIND(fInv_, "FInv");

    BIND(sinc_, "Sinc");             BIND(sumOfSquares_, "SumOfSquares");
    BIND(meanAbsoluteDeviation_, "MeanAbsoluteDeviation");
    BIND(dotProduct_, "DotProduct");
    BIND(complexAdd_, "ComplexAdd"); BIND(complexSub_, "ComplexSub");
    BIND(complexMul_, "ComplexMul"); BIND(complexDiv_, "ComplexDiv");
    BIND(complexAbs_, "ComplexAbs"); BIND(complexArg_, "ComplexArg");

#undef BIND

    return true;
}

} // namespace nim