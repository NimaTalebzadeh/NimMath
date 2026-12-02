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

    /* extended special functions and distributions */
    const auto beta  = g_dll.get<BinFn>("Beta");
    const auto igam  = g_dll.get<BinFn>("IncompleteGamma");
    const auto ibeta = g_dll.get<double(NIM_CALL*)(double, double, double)>("IncompleteBeta");
    const auto legendre = g_dll.get<double(NIM_CALL*)(int, double)>("LegendreP");
    const auto sbj   = g_dll.get<double(NIM_CALL*)(int, double)>("SphericalBesselJ");
    const auto ncdf  = g_dll.get<UnFn>("NormCDF");
    const auto ninv  = g_dll.get<UnFn>("NormInv");
    const auto chic  = g_dll.get<BinFn>("ChiSquareCDF");
    const auto tcdf  = g_dll.get<BinFn>("TCDF");
    const auto tinv  = g_dll.get<BinFn>("TInv");
    const auto fcdf  = g_dll.get<double(NIM_CALL*)(double, double, double)>("FCDF");
    const auto finv  = g_dll.get<double(NIM_CALL*)(double, double, double)>("FInv");
    const auto sinc  = g_dll.get<UnFn>("Sinc");

    CHECK(close(beta(2.0, 3.0), 1.0 / 12.0, 1e-14));
    CHECK(close(beta(0.5, 0.5), 3.14159265358979323846, 1e-14));
    CHECK(close(igam(1.0, 1.0), 0.632120558828557678, 1e-13));
    CHECK(close(igam(2.0, 3.0), 0.800851726528544198, 1e-13));
    CHECK(close(ibeta(2.0, 3.0, 0.5), 0.6875, 1e-14));
    CHECK(close(ibeta(1.0, 1.0, 0.3), 0.3, 1e-13));
    CHECK(close(legendre(2, 0.5), -0.125, 1e-14));
    CHECK(close(legendre(3, 0.5), -0.4375, 1e-14));
    CHECK(close(sbj(0, 1.0), 0.841470984807896507, 1e-13));
    CHECK(close(sbj(1, 1.0), 0.301168678939756789, 1e-13));
    CHECK(close(ncdf(1.96), 0.975002104851779522, 1e-13));
    CHECK(close(ncdf(0.0), 0.5, 1e-15));
    CHECK(close(ninv(0.975), 1.959963984540054, 1e-12));
    CHECK(close(chic(3.84145882069, 1.0), 0.95, 1e-11));
    CHECK(close(tcdf(2.0, 10.0), 0.963305982615, 1e-11));
    CHECK(close(tinv(0.975, 10.0), 2.2281388519649385, 1e-11));
    CHECK(close(fcdf(1.0, 5.0, 10.0), 0.534880573462, 1e-11));
    CHECK(close(finv(0.95, 5.0, 10.0), 3.325834530413, 1e-11));
    CHECK(close(sinc(0.0), 1.0, 1e-15));
    CHECK(close(sinc(1.0), 0.841470984807896507, 1e-13));

    /* expression evaluator */
    {
        const auto eval = g_dll.get<double(NIM_CALL*)(const char*)>("NimMath_Evaluate");
        CHECK(close(eval("2+3*4"), 14.0));
        CHECK(close(eval("(2+3)*4"), 20.0));
        CHECK(close(eval("2^10"), 1024.0));
        CHECK(close(eval("2^3^2"), 512.0));        /* right associative */
        CHECK(close(eval("-3^2"), -9.0));          /* unary looser than ^ */
        CHECK(close(eval("5!"), 120.0));
        CHECK(close(eval("10%3"), 1.0));
        CHECK(close(eval("50%"), 0.5));
        CHECK(close(eval("sin(cos(0.5))+2"), std::sin(std::cos(0.5)) + 2.0));
        CHECK(close(eval("sqrt(16)"), 4.0));
        CHECK(close(eval("ln(exp(1))"), 1.0));
        clr();
        CHECK(std::isnan(eval("1/0")));
        CHECK(lastError() == NIM_ERR_DIVISION_BY_ZERO);
        clr();
        CHECK(std::isnan(eval("sin(1")));

        /* full engine surface through the evaluator */
        CHECK(close(eval("exp2(10)"), 1024.0));
        CHECK(close(eval("log1p(0)"), 0.0));
        CHECK(close(eval("fact2(7)"), 105.0));
        CHECK(close(eval("comb(10,3)"), 120.0));
        CHECK(close(eval("gcd(48,36)"), 12.0));
        CHECK(close(eval("fib(15)"), 610.0));
        CHECK(close(eval("nextprime(100)"), 101.0));
        CHECK(close(eval("beta(2,3)"), 1.0 / 12.0));
        CHECK(close(eval("legendre(3,0.5)"), -0.4375));
        CHECK(close(eval("ncdf(0)"), 0.5));
        CHECK(close(eval("clamp(15,0,10)"), 10.0));
    }

    /* constants */
    CHECK(close(cst(NIM_CONST_PI), 3.14159265358979323846));
    CHECK(close(cst(NIM_CONST_E), 2.71828182845904523536));
    CHECK(close(cst(NIM_CONST_PHI), 1.61803398874989484820));
    CHECK(close(cst(NIM_CONST_CATALAN), 0.91596559417721901505));
    CHECK(close(cst(NIM_CONST_APERY), 1.20205690315959428540));
    clr();
    CHECK(std::isnan(cst(-1)));
    CHECK(lastError() == NIM_ERR_INVALID_ARGUMENT);

    std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
    FreeLibrary(g_dll.module);
    return g_failures == 0 ? 0 : 1;
}