/* Assertion-based test suite. Loads NimMath.dll dynamically and exercises
 * correctness and edge cases. No framework: a failing assertion prints the
 * expression and the file/line, and the process exits non-zero. */

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>

#include "NimMathTypes.h"

namespace
{

int g_failures = 0;
int g_checks = 0;

struct Dll
{
    HMODULE module = nullptr;

    template <class Fn>
    Fn get(const char* name)
    {
        auto fn = reinterpret_cast<Fn>(GetProcAddress(module, name));
        if (!fn)
        {
            std::printf("FATAL: missing export %s\n", name);
            std::exit(2);
        }
        return fn;
    }
};

Dll g_dll;

using BinFn = double(NIM_CALL*)(double, double);
using UnFn = double(NIM_CALL*)(double);
using ErrFn = int(NIM_CALL*)();
using ConstFn = double(NIM_CALL*)(int);
using SetModeFn = int(NIM_CALL*)(int);

#define CHECK(expr)                                                       \
    do                                                                    \
    {                                                                     \
        ++g_checks;                                                       \
        if (!(expr))                                                      \
        {                                                                 \
            ++g_failures;                                                 \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);   \
        }                                                                 \
    } while (0)

bool close(double a, double b, double eps = 1e-12)
{
    const double scale = std::max(1.0, std::max(std::fabs(a), std::fabs(b)));
    return std::fabs(a - b) <= eps * scale;
}

int lastError()
{
    static auto fn = g_dll.get<ErrFn>("NimMath_GetLastErrorCode");
    return fn();
}

} // namespace

int main()
{
    g_dll.module = LoadLibraryA("NimMath.dll");
    if (!g_dll.module)
    {
        std::printf("FATAL: cannot load NimMath.dll (error %lu)\n", GetLastError());
        return 2;
    }

    const auto add  = g_dll.get<BinFn>("Add");
    const auto div  = g_dll.get<BinFn>("Divide");
    const auto rem  = g_dll.get<BinFn>("Remainder");
    const auto pow  = g_dll.get<BinFn>("Power");
    const auto sqrt = g_dll.get<UnFn>("SquareRoot");
    const auto cbrt = g_dll.get<UnFn>("CubeRoot");
    const auto nth  = g_dll.get<BinFn>("NthRoot");
    const auto sin  = g_dll.get<UnFn>("Sin");
    const auto tan  = g_dll.get<UnFn>("Tan");
    const auto asin = g_dll.get<UnFn>("ArcSin");
    const auto ln   = g_dll.get<UnFn>("Log");
    const auto l1p  = g_dll.get<UnFn>("Log1p");
    const auto em1  = g_dll.get<UnFn>("Expm1");
    const auto fact = g_dll.get<double(NIM_CALL*)(unsigned int)>("Factorial");
    const auto comb = g_dll.get<double(NIM_CALL*)(unsigned int, unsigned int)>("Combinations");
    const auto gcd  = g_dll.get<double(NIM_CALL*)(unsigned long long, unsigned long long)>("Gcd");
    const auto fib  = g_dll.get<double(NIM_CALL*)(unsigned int)>("Fibonacci");
    const auto isp  = g_dll.get<int(NIM_CALL*)(unsigned long long)>("IsPrime");
    const auto npr  = g_dll.get<unsigned long long(NIM_CALL*)(unsigned long long)>("NextPrime");
    const auto mdp  = g_dll.get<unsigned long long(NIM_CALL*)(unsigned long long, unsigned long long, unsigned long long)>("ModPow");
    const auto mdi  = g_dll.get<unsigned long long(NIM_CALL*)(unsigned long long, unsigned long long)>("ModInverse");
    const auto tot  = g_dll.get<unsigned long long(NIM_CALL*)(unsigned long long)>("Totient");
    const auto mean = g_dll.get<double(NIM_CALL*)(const double*, unsigned int)>("Mean");
    const auto med  = g_dll.get<double(NIM_CALL*)(const double*, unsigned int)>("Median");
    const auto sdev = g_dll.get<double(NIM_CALL*)(const double*, unsigned int)>("StdDev");
    const auto pvar = g_dll.get<double(NIM_CALL*)(const double*, unsigned int)>("PopulationVariance");
    const auto cst  = g_dll.get<ConstFn>("NimMath_GetConstant");
    const auto setm = g_dll.get<SetModeFn>("NimMath_SetAngleMode");
    const auto clr  = g_dll.get<void(NIM_CALL*)()>("NimMath_ClearLastError");

    /* arithmetic */
    CHECK(close(add(2.0, 3.0), 5.0));
    CHECK(close(div(1.0, 4.0), 0.25));
    clr();
    CHECK(std::isnan(div(1.0, 0.0)));
    CHECK(lastError() == NIM_ERR_DIVISION_BY_ZERO);
    CHECK(close(rem(10.0, 6.0), -2.0));

    /* powers and roots */
    CHECK(close(pow(2.0, 10.0), 1024.0));
    clr();
    CHECK(std::isnan(pow(-2.0, 0.5)));
    CHECK(lastError() == NIM_ERR_DOMAIN);
    CHECK(close(sqrt(144.0), 12.0));
    CHECK(close(cbrt(-27.0), -3.0));
    CHECK(close(nth(-32.0, 5.0), -2.0));
    /* Overflow returns +inf with the overflow code, not NaN (a real app must be
     * able to tell "too large" from "invalid"). */
    clr();
    const double huge = pow(1e300, 2.0);
    CHECK(std::isinf(huge) && huge > 0.0);
    CHECK(lastError() == NIM_ERR_OVERFLOW);
    clr();
    CHECK(std::isnan(sqrt(-1.0)));
    CHECK(lastError() == NIM_ERR_DOMAIN);

    /* trigonometry and angle mode */
    CHECK(close(sin(0.0), 0.0));
    CHECK(close(sin(1.5707963267948966192), 1.0));
    setm(NIM_ANGLE_DEGREES);
    CHECK(close(sin(90.0), 1.0));
    CHECK(close(asin(0.5), 30.0));
    clr();
    CHECK(std::isnan(tan(90.0)));
    CHECK(lastError() == NIM_ERR_DOMAIN);
    setm(NIM_ANGLE_RADIANS);
    CHECK(close(asin(1.0), 1.5707963267948966192));

    /* logs */
    CHECK(close(ln(1.0), 0.0));
    CHECK(close(l1p(1e-15), 1e-15, 1e-9));
    CHECK(close(em1(1e-15), 1e-15, 1e-9));
    clr();
    CHECK(std::isnan(ln(-1.0)));
    CHECK(lastError() == NIM_ERR_DOMAIN);

    /* combinatorics */
    CHECK(close(fact(0u), 1.0));
    CHECK(close(fact(5u), 120.0));
    CHECK(close(fact(20u), 2432902008176640000.0));
    CHECK(close(comb(52u, 5u), 2598960.0));
    CHECK(close(gcd(1071ull, 462ull), 21.0));
    CHECK(close(fib(10u), 55.0));
    CHECK(close(fib(92u), 7540113804746346429.0));

    /* number theory */
    CHECK(isp(2ull) == 1);
    CHECK(isp(1ull) == 0);
    CHECK(isp(97ull) == 1);
    CHECK(isp(100ull) == 0);
    CHECK(isp(4294967291ull) == 1); /* largest 32-bit prime */
    CHECK(isp(18446744073709551557ull) == 1); /* largest 64-bit prime */
    CHECK(npr(10ull) == 11ull);
    CHECK(npr(100ull) == 101ull);
    CHECK(mdp(2ull, 10ull, 1000ull) == 24ull);
    CHECK(mdi(3ull, 11ull) == 4ull);
    CHECK(tot(36ull) == 12ull);
    CHECK(tot(1ull) == 1ull);

    /* statistics */
    const std::vector<double> data{ 2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0 };
    CHECK(close(mean(data.data(), 8u), 5.0));
    CHECK(close(med(data.data(), 8u), 4.5));
    CHECK(close(pvar(data.data(), 8u), 4.0));
    CHECK(close(sdev(data.data(), 8u), 2.1380899352993951, 1e-9));
    clr();
    CHECK(std::isnan(mean(nullptr, 0u)));
    CHECK(lastError() == NIM_ERR_EMPTY_INPUT);

    /* special functions: the two that were once broken */
    const auto erf   = g_dll.get<UnFn>("Erf");
    const auto erfinv = g_dll.get<UnFn>("ErfInv");
    const auto gamma = g_dll.get<UnFn>("Gamma");
    const auto bessel = g_dll.get<double(NIM_CALL*)(int, double)>("BesselJ");

    CHECK(close(erfinv(0.0), 0.0));
    /* Round trip must reproduce the input, not merely land near a root. */
    CHECK(close(erf(erfinv(0.999999)), 0.999999, 1e-10));
    CHECK(close(erf(erfinv(0.5)), 0.5, 1e-12));
    CHECK(close(erf(erfinv(-0.75)), -0.75, 1e-12));
    CHECK(close(gamma(0.5), 1.7724538509055159, 1e-14));
    CHECK(close(gamma(5.0), 24.0, 1e-13));
    CHECK(close(gamma(-0.5), -3.5449077018110318, 1e-13));
    CHECK(close(bessel(0, 1.0), 0.765197686557967, 1e-12));
    CHECK(close(bessel(0, 10.0), -0.245935764451348, 1e-11));
    CHECK(close(bessel(1, 1.0), 0.440050585744933, 1e-12));
    CHECK(close(bessel(5, 2.0), 0.00703962975587, 1e-12));
    CHECK(close(bessel(0, 50.0), 0.0558123276692, 1e-10)); /* Miller path */
    clr();
    CHECK(std::isnan(erfinv(1.0)));
    CHECK(lastError() == NIM_ERR_DOMAIN);

    /* constants */
    CHECK(close(cst(NIM_CONST_PI), 3.14159265358979323846));
    CHECK(close(cst(NIM_CONST_E), 2.71828182845904523536));
    CHECK(close(cst(NIM_CONST_PHI), 1.61803398874989484820));
    clr();
    CHECK(std::isnan(cst(-1)));
    CHECK(lastError() == NIM_ERR_INVALID_ARGUMENT);

    std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
    FreeLibrary(g_dll.module);
    return g_failures == 0 ? 0 : 1;
}