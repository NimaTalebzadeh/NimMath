/* Interactive scientific calculator. Performs no mathematics: every result comes
 * from NimMath.dll through function pointers resolved at startup. */

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

#include <conio.h>

#include <cctype>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "NimMathTypes.h"

namespace
{

/* ------------------------------------------------- function pointers */

using BinFn = double(NIM_CALL*)(double, double);
using UnFn = double(NIM_CALL*)(double);
using StatFn = double(NIM_CALL*)(const double*, unsigned int);
using UIntFn = double(NIM_CALL*)(unsigned int);
using UInt2Fn = double(NIM_CALL*)(unsigned int, unsigned int);
using ULLFn = double(NIM_CALL*)(unsigned long long, unsigned long long);
using ULL1Fn = unsigned long long(NIM_CALL*)(unsigned long long);
using ULL3Fn = unsigned long long(NIM_CALL*)(unsigned long long,
                                             unsigned long long,
                                             unsigned long long);
using IntFn = int(NIM_CALL*)(unsigned long long);
using Int2Fn = int(NIM_CALL*)(unsigned long long, unsigned long long);
using ConstFn = double(NIM_CALL*)(int);
using GetModeFn = int(NIM_CALL*)();
using SetModeFn = int(NIM_CALL*)(int);
using ErrFn = int(NIM_CALL*)();
using MsgFn = const char*(NIM_CALL*)();

struct Api
{
    HMODULE module = nullptr;

    ErrFn lastError = nullptr;
    MsgFn lastErrorText = nullptr;
    GetModeFn getMode = nullptr;
    SetModeFn setMode = nullptr;
    ConstFn constant = nullptr;

    BinFn add = nullptr, sub = nullptr, mul = nullptr, div = nullptr;
    BinFn mod = nullptr, remainder = nullptr, min = nullptr, max = nullptr;
    BinFn power = nullptr, nthRoot = nullptr, logBase = nullptr, arcTan2 = nullptr;
    BinFn hypot = nullptr;
    UnFn abs = nullptr, negate = nullptr, reciprocal = nullptr, sign = nullptr;
    UnFn sqrt = nullptr, cbrt = nullptr, square = nullptr, cube = nullptr;
    UnFn exp = nullptr, exp2 = nullptr, exp10 = nullptr, expm1 = nullptr;
    UnFn ln = nullptr, log10 = nullptr, log2 = nullptr, log1p = nullptr;
    UnFn sin = nullptr, cos = nullptr, tan = nullptr, cot = nullptr;
    UnFn sec = nullptr, csc = nullptr, asin = nullptr, acos = nullptr;
    UnFn atan = nullptr, acot = nullptr, asec = nullptr, acsc = nullptr;
    UnFn sinh = nullptr, cosh = nullptr, tanh = nullptr, coth = nullptr;
    UnFn sech = nullptr, csch = nullptr, asinh = nullptr, acosh = nullptr;
    UnFn atanh = nullptr, acoth = nullptr, asech = nullptr, acsch = nullptr;
    UnFn floor = nullptr, ceil = nullptr, round = nullptr, trunc = nullptr;
    UnFn frac = nullptr, degToRad = nullptr, radToDeg = nullptr;
    UnFn gamma = nullptr, lgamma = nullptr, erf = nullptr, erfc = nullptr;
    UnFn erfInv = nullptr;

    UIntFn factorial = nullptr, doubleFactorial = nullptr, fibonacci = nullptr;
    UInt2Fn permutations = nullptr, combinations = nullptr, binomial = nullptr;
    ULLFn gcd = nullptr, lcm = nullptr;
    IntFn isPrime = nullptr;
    Int2Fn isDivisible = nullptr;
    ULL1Fn nextPrime = nullptr, prevPrime = nullptr, totient = nullptr;
    ULL3Fn modPow = nullptr;

    StatFn sum = nullptr, product = nullptr, mean = nullptr, median = nullptr;
    StatFn mode = nullptr, variance = nullptr, stdDev = nullptr;
    StatFn popVariance = nullptr, sampVariance = nullptr;
    StatFn arrayMin = nullptr, arrayMax = nullptr;
};

template <class Fn>
bool resolve(HMODULE module, const char* name, Fn& out)
{
    out = reinterpret_cast<Fn>(GetProcAddress(module, name));
    if (!out)
    {
        std::cerr << "Missing export: " << name << "\n";
        return false;
    }
    return true;
}

bool loadApi(Api& api)
{
    api.module = LoadLibraryA("NimMath.dll");
    if (!api.module)
    {
        std::cerr << "Error: could not load NimMath.dll (error "
                  << GetLastError() << ")\n";
        return false;
    }

#define R(field, name) if (!resolve(api.module, name, api.field)) return false
    R(lastError, "NimMath_GetLastErrorCode");
    R(lastErrorText, "NimMath_GetLastErrorMessage");
    R(getMode, "NimMath_GetAngleMode");
    R(setMode, "NimMath_SetAngleMode");
    R(constant, "NimMath_GetConstant");
    R(add, "Add");                R(sub, "Subtract");
    R(mul, "Multiply");           R(div, "Divide");
    R(mod, "Modulo");             R(remainder, "Remainder");
    R(min, "Minimum");            R(max, "Maximum");
    R(abs, "Abs");                R(negate, "Negate");
    R(reciprocal, "Reciprocal");  R(sign, "Sign");
    R(power, "Power");            R(sqrt, "SquareRoot");
    R(cbrt, "CubeRoot");          R(nthRoot, "NthRoot");
    R(square, "Square");          R(cube, "Cube");
    R(exp, "Exp");                R(exp2, "Exp2");
    R(exp10, "Exp10");            R(expm1, "Expm1");
    R(ln, "Log");                 R(log10, "Log10");
    R(log2, "Log2");              R(logBase, "LogBase");
    R(log1p, "Log1p");
    R(sin, "Sin");                R(cos, "Cos");
    R(tan, "Tan");                R(cot, "Cot");
    R(sec, "Sec");                R(csc, "Csc");
    R(asin, "ArcSin");            R(acos, "ArcCos");
    R(atan, "ArcTan");            R(acot, "ArcCot");
    R(asec, "ArcSec");            R(acsc, "ArcCsc");
    R(arcTan2, "ArcTan2");
    R(sinh, "Sinh");              R(cosh, "Cosh");
    R(tanh, "Tanh");              R(coth, "Coth");
    R(sech, "Sech");              R(csch, "Csch");
    R(asinh, "Asinh");            R(acosh, "Acosh");
    R(atanh, "Atanh");            R(acoth, "Acoth");
    R(asech, "Asech");            R(acsch, "Acsch");
    R(factorial, "Factorial");    R(doubleFactorial, "DoubleFactorial");
    R(permutations, "Permutations");
    R(combinations, "Combinations");
    R(binomial, "Binomial");
    R(gcd, "Gcd");                R(lcm, "Lcm");
    R(fibonacci, "Fibonacci");
    R(isPrime, "IsPrime");
    R(nextPrime, "NextPrime");    R(prevPrime, "PreviousPrime");
    R(isDivisible, "IsDivisible");
    R(modPow, "ModPow");          R(totient, "Totient");
    R(floor, "Floor");            R(ceil, "Ceil");
    R(round, "Round");            R(trunc, "Truncate");
    R(frac, "FractionalPart");
    R(degToRad, "DegreesToRadians");
    R(radToDeg, "RadiansToDegrees");
    R(sum, "Sum");                R(product, "Product");
    R(mean, "Mean");              R(median, "Median");
    R(mode, "Mode");              R(variance, "Variance");
    R(stdDev, "StdDev");
    R(popVariance, "PopulationVariance");
    R(sampVariance, "SampleVariance");
    R(arrayMin, "ArrayMin");      R(arrayMax, "ArrayMax");
    R(gamma, "Gamma");            R(lgamma, "LogGamma");
    R(erf, "Erf");                R(erfc, "Erfc");
    R(erfInv, "ErfInv");          R(hypot, "Hypot");
#undef R
    return true;
}

/* ------------------------------------------------------------- input */

bool readDouble(double& value)
{
    if (!(std::cin >> value))
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return false;
    }
    return true;
}

bool readInteger(unsigned long long& value)
{
    if (!(std::cin >> value))
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return false;
    }
    return true;
}

/* ----------------------------------------------------------- output */

const Api* g_api = nullptr;

void showError()
{
    if (g_api && g_api->lastError)
    {
        std::cout << "\n  Error: " << g_api->lastErrorText()
                  << " (code " << g_api->lastError() << ")\n";
    }
}

void show(double value)
{
    if (g_api && g_api->lastError && g_api->lastError() != NIM_OK)
    {
        showError();
        return;
    }
    std::cout << "\n  = " << std::setprecision(15) << value << "\n";
}

void showInteger(unsigned long long value)
{
    if (g_api && g_api->lastError && g_api->lastError() != NIM_OK)
    {
        showError();
        return;
    }
    std::cout << "\n  = " << value << "\n";
}

void showBool(int value)
{
    if (g_api && g_api->lastError && g_api->lastError() != NIM_OK)
    {
        showError();
        return;
    }
    std::cout << "\n  = " << (value == 1 ? "yes" : "no") << "\n";
}

/* Reads one operand, invokes the operation, prints the result. */
template <class Fn>
void unary(Fn fn, const char* prompt)
{
    double x = 0.0;
    std::cout << prompt;
    if (!readDouble(x)) { std::cout << "  Invalid input.\n"; return; }
    show(fn(x));
}

template <class Fn>
void binary(Fn fn, const char* a, const char* b)
{
    double x = 0.0, y = 0.0;
    std::cout << a;
    if (!readDouble(x)) { std::cout << "  Invalid input.\n"; return; }
    std::cout << b;
    if (!readDouble(y)) { std::cout << "  Invalid input.\n"; return; }
    show(fn(x, y));
}

bool readVector(std::vector<double>& values)
{
    std::string line;
    std::cout << "Enter numbers separated by spaces: ";
    std::cin >> std::ws;
    std::getline(std::cin, line);

    values.clear();
    std::size_t pos = 0;
    while (pos < line.size())
    {
        while (pos < line.size() && std::isspace(static_cast<unsigned char>(line[pos])))
        {
            ++pos;
        }
        if (pos >= line.size())
        {
            break;
        }
        std::size_t end = pos;
        while (end < line.size() && !std::isspace(static_cast<unsigned char>(line[end])))
        {
            ++end;
        }
        try
        {
            values.push_back(std::stod(line.substr(pos, end - pos)));
        }
        catch (...)
        {
            return false;
        }
        pos = end;
    }
    return !values.empty();
}

/* ---------------------------------------------------------- menus */

void menuBasic(const Api& api)
{
    int choice = 0;
    std::cout << "\n1 add  2 subtract  3 multiply  4 divide  5 modulo  6 remainder\n"
                 "7 abs  8 negate  9 reciprocal  10 min  11 max  12 clamp  13 sign\n"
                 "Select: ";
    if (!(std::cin >> choice)) { std::cin.clear(); std::cin.ignore(1000, '\n'); return; }

    switch (choice)
    {
        case 1: binary(api.add, "a: ", "b: "); break;
        case 2: binary(api.sub, "a: ", "b: "); break;
        case 3: binary(api.mul, "a: ", "b: "); break;
        case 4: binary(api.div, "a: ", "b: "); break;
        case 5: binary(api.mod, "a: ", "b: "); break;
        case 6: binary(api.remainder, "a: ", "b: "); break;
        case 7: unary(api.abs, "x: "); break;
        case 8: unary(api.negate, "x: "); break;
        case 9: unary(api.reciprocal, "x: "); break;
        case 10: binary(api.min, "a: ", "b: "); break;
        case 11: binary(api.max, "a: ", "b: "); break;
        case 13: unary(api.sign, "x: "); break;
        case 12:
        {
            double x = 0.0, lo = 0.0, hi = 0.0;
            std::cout << "x: ";
            if (!readDouble(x)) { std::cout << "  Invalid input.\n"; return; }
            std::cout << "lo: ";
            if (!readDouble(lo)) { std::cout << "  Invalid input.\n"; return; }
            std::cout << "hi: ";
            if (!readDouble(hi)) { std::cout << "  Invalid input.\n"; return; }
            /* NimMath.Clamp through the same dynamic pointer the app uses. */
            using ClampFn = double(NIM_CALL*)(double, double, double);
            auto clampFn = reinterpret_cast<ClampFn>(
                GetProcAddress(api.module, "Clamp"));
            if (!clampFn) { std::cout << "  Missing export: Clamp\n"; return; }
            show(clampFn(x, lo, hi));
            break;
        }
        default: std::cout << "  Invalid choice.\n";
    }
}

void menuPowers(const Api& api)
{
    int choice = 0;
    std::cout << "\n1 power  2 sqrt  3 cbrt  4 nth root  5 square  6 cube  7 exp\n"
                 "Select: ";
    if (!(std::cin >> choice)) { std::cin.clear(); std::cin.ignore(1000, '\n'); return; }

    switch (choice)
    {
        case 1: binary(api.power, "base: ", "exponent: "); break;
        case 2: unary(api.sqrt, "x: "); break;
        case 3: unary(api.cbrt, "x: "); break;
        case 4: binary(api.nthRoot, "x: ", "n: "); break;
        case 5: unary(api.square, "x: "); break;
        case 6: unary(api.cube, "x: "); break;
        case 7: unary(api.exp, "x: "); break;
        default: std::cout << "  Invalid choice.\n";
    }
}

void menuTrig(const Api& api)
{
    int choice = 0;
    std::cout << "\n1 sin  2 cos  3 tan  4 cot  5 sec  6 csc\n"
                 "7 asin  8 acos  9 atan  10 acot  11 asec  12 acsc  13 atan2\n"
                 "Select: ";
    if (!(std::cin >> choice)) { std::cin.clear(); std::cin.ignore(1000, '\n'); return; }

    switch (choice)
    {
        case 1: unary(api.sin, "angle: "); break;
        case 2: unary(api.cos, "angle: "); break;
        case 3: unary(api.tan, "angle: "); break;
        case 4: unary(api.cot, "angle: "); break;
        case 5: unary(api.sec, "angle: "); break;
        case 6: unary(api.csc, "angle: "); break;
        case 7: unary(api.asin, "x: "); break;
        case 8: unary(api.acos, "x: "); break;
        case 9: unary(api.atan, "x: "); break;
        case 10: unary(api.acot, "x: "); break;
        case 11: unary(api.asec, "x: "); break;
        case 12: unary(api.acsc, "x: "); break;
        case 13: binary(api.arcTan2, "y: ", "x: "); break;
        default: std::cout << "  Invalid choice.\n";
    }
}

void menuHyperbolic(const Api& api)
{
    int choice = 0;
    std::cout << "\n1 sinh  2 cosh  3 tanh  4 coth  5 sech  6 csch\n"
                 "7 asinh  8 acosh  9 atanh  10 acoth  11 asech  12 acsch\n"
                 "Select: ";
    if (!(std::cin >> choice)) { std::cin.clear(); std::cin.ignore(1000, '\n'); return; }

    switch (choice)
    {
        case 1: unary(api.sinh, "x: "); break;
        case 2: unary(api.cosh, "x: "); break;
        case 3: unary(api.tanh, "x: "); break;
        case 4: unary(api.coth, "x: "); break;
        case 5: unary(api.sech, "x: "); break;
        case 6: unary(api.csch, "x: "); break;
        case 7: unary(api.asinh, "x: "); break;
        case 8: unary(api.acosh, "x: "); break;
        case 9: unary(api.atanh, "x: "); break;
        case 10: unary(api.acoth, "x: "); break;
        case 11: unary(api.asech, "x: "); break;
        case 12: unary(api.acsch, "x: "); break;
        default: std::cout << "  Invalid choice.\n";
    }
}

void menuLogs(const Api& api)
{
    int choice = 0;
    std::cout << "\n1 ln  2 log10  3 log2  4 log(base)  5 exp  6 10^x  7 2^x\n"
                 "8 log1p  9 expm1\n"
                 "Select: ";
    if (!(std::cin >> choice)) { std::cin.clear(); std::cin.ignore(1000, '\n'); return; }

    switch (choice)
    {
        case 1: unary(api.ln, "x: "); break;
        case 2: unary(api.log10, "x: "); break;
        case 3: unary(api.log2, "x: "); break;
        case 4: binary(api.logBase, "x: ", "base: "); break;
        case 5: unary(api.exp, "x: "); break;
        case 6: unary(api.exp10, "x: "); break;
        case 7: unary(api.exp2, "x: "); break;
        case 8: unary(api.log1p, "x: "); break;
        case 9: unary(api.expm1, "x: "); break;
        default: std::cout << "  Invalid choice.\n";
    }
}

void menuCombinatorics(const Api& api)
{
    int choice = 0;
    std::cout << "\n1 n!  2 n!!  3 P(n,k)  4 C(n,k)  5 binomial  6 gcd  7 lcm\n"
                 "8 fibonacci  9 int power\n"
                 "Select: ";
    if (!(std::cin >> choice)) { std::cin.clear(); std::cin.ignore(1000, '\n'); return; }

    unsigned long long a = 0, b = 0;
    switch (choice)
    {
        case 1:
            std::cout << "n: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            showInteger(static_cast<unsigned long long>(
                api.factorial(static_cast<unsigned int>(a))));
            break;
        case 2:
            std::cout << "n: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            showInteger(static_cast<unsigned long long>(
                api.doubleFactorial(static_cast<unsigned int>(a))));
            break;
        case 3:
            std::cout << "n: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            std::cout << "k: ";
            if (!readInteger(b)) { std::cout << "  Invalid input.\n"; return; }
            showInteger(static_cast<unsigned long long>(
                api.permutations(static_cast<unsigned int>(a),
                                 static_cast<unsigned int>(b))));
            break;
        case 4:
        case 5:
            std::cout << "n: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            std::cout << "k: ";
            if (!readInteger(b)) { std::cout << "  Invalid input.\n"; return; }
            showInteger(static_cast<unsigned long long>(
                (choice == 4 ? api.combinations : api.binomial)(
                    static_cast<unsigned int>(a), static_cast<unsigned int>(b))));
            break;
        case 6:
        case 7:
            std::cout << "a: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            std::cout << "b: ";
            if (!readInteger(b)) { std::cout << "  Invalid input.\n"; return; }
            showInteger(static_cast<unsigned long long>(
                (choice == 6 ? api.gcd : api.lcm)(a, b)));
            break;
        case 8:
            std::cout << "n: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            showInteger(static_cast<unsigned long long>(
                api.fibonacci(static_cast<unsigned int>(a))));
            break;
        case 9:
        {
            long long base = 0;
            unsigned int exponent = 0;
            std::cout << "base: ";
            if (!(std::cin >> base)) { std::cin.clear(); std::cin.ignore(1000, '\n'); return; }
            std::cout << "exponent: ";
            if (!(std::cin >> exponent)) { std::cin.clear(); std::cin.ignore(1000, '\n'); return; }
            using IntPowFn = double(NIM_CALL*)(long long, unsigned int);
            auto fn = reinterpret_cast<IntPowFn>(GetProcAddress(api.module, "IntPow"));
            if (!fn) { std::cout << "  Missing export: IntPow\n"; return; }
            show(fn(base, exponent));
            break;
        }
        default: std::cout << "  Invalid choice.\n";
    }
}

void menuNumberTheory(const Api& api)
{
    int choice = 0;
    std::cout << "\n1 is prime  2 factorise  3 next prime  4 previous prime\n"
                 "5 divisible  6 modular power  7 modular inverse  8 totient\n"
                 "Select: ";
    if (!(std::cin >> choice)) { std::cin.clear(); std::cin.ignore(1000, '\n'); return; }

    unsigned long long a = 0, b = 0, c = 0;
    switch (choice)
    {
        case 1:
            std::cout << "n: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            showBool(api.isPrime(a));
            break;
        case 2:
        {
            std::cout << "n: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            using FactorFn = unsigned int(NIM_CALL*)(unsigned long long,
                                                     unsigned long long*,
                                                     unsigned int);
            auto fn = reinterpret_cast<FactorFn>(GetProcAddress(api.module, "PrimeFactors"));
            if (!fn) { std::cout << "  Missing export: PrimeFactors\n"; return; }
            unsigned long long factors[32] = {};
            const unsigned int count = fn(a, factors, 32);
            if (api.lastError() != NIM_OK || count == 0)
            {
                showError();
                break;
            }
            std::cout << "\n  =";
            for (unsigned int i = 0; i < count; ++i)
            {
                std::cout << ' ' << factors[i];
            }
            std::cout << "\n";
            break;
        }
        case 3:
        case 4:
            std::cout << "n: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            showInteger((choice == 3 ? api.nextPrime : api.prevPrime)(a));
            break;
        case 5:
            std::cout << "a: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            std::cout << "b: ";
            if (!readInteger(b)) { std::cout << "  Invalid input.\n"; return; }
            showBool(api.isDivisible(a, b));
            break;
        case 6:
        case 7:
            std::cout << "a: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            std::cout << (choice == 6 ? "exponent: " : "modulus: ");
            if (!readInteger(b)) { std::cout << "  Invalid input.\n"; return; }
            if (choice == 6)
            {
                std::cout << "modulus: ";
                if (!readInteger(c)) { std::cout << "  Invalid input.\n"; return; }
                showInteger(api.modPow(a, b, c));
            }
            else
            {
                using InvFn = unsigned long long(NIM_CALL*)(unsigned long long,
                                                            unsigned long long);
                auto fn = reinterpret_cast<InvFn>(GetProcAddress(api.module, "ModInverse"));
                if (!fn) { std::cout << "  Missing export: ModInverse\n"; return; }
                showInteger(fn(a, b));
            }
            break;
        case 8:
            std::cout << "n: ";
            if (!readInteger(a)) { std::cout << "  Invalid input.\n"; return; }
            showInteger(api.totient(a));
            break;
        default: std::cout << "  Invalid choice.\n";
    }
}

void menuStatistics(const Api& api)
{
    int choice = 0;
    std::cout << "\n1 mean  2 median  3 mode  4 variance  5 std dev\n"
                 "6 population variance  7 sample variance  8 sum  9 product\n"
                 "10 min  11 max\n"
                 "Select: ";
    if (!(std::cin >> choice)) { std::cin.clear(); std::cin.ignore(1000, '\n'); return; }

    std::vector<double> values;
    if (!readVector(values))
    {
        std::cout << "  Need at least one valid number.\n";
        return;
    }

    StatFn fn = nullptr;
    switch (choice)
    {
        case 1: fn = api.mean; break;
        case 2: fn = api.median; break;
        case 3: fn = api.mode; break;
        case 4: fn = api.variance; break;
        case 5: fn = api.stdDev; break;
        case 6: fn = api.popVariance; break;
        case 7: fn = api.sampVariance; break;
        case 8: fn = api.sum; break;
        case 9: fn = api.product; break;
        case 10: fn = api.arrayMin; break;
        case 11: fn = api.arrayMax; break;
        default: std::cout << "  Invalid choice.\n"; return;
    }
    show(fn(values.data(), static_cast<unsigned int>(values.size())));
}

void menuSpecial(const Api& api)
{
    int choice = 0;
    std::cout << "\n1 gamma  2 log-gamma  3 erf  4 erfc  5 erf-inverse\n"
                 "6 hypot  7 round  8 floor  9 ceil  10 truncate  11 fractional part\n"
                 "Select: ";
    if (!(std::cin >> choice)) { std::cin.clear(); std::cin.ignore(1000, '\n'); return; }

    switch (choice)
    {
        case 1: unary(api.gamma, "x: "); break;
        case 2: unary(api.lgamma, "x: "); break;
        case 3: unary(api.erf, "x: "); break;
        case 4: unary(api.erfc, "x: "); break;
        case 5: unary(api.erfInv, "p: "); break;
        case 6: binary(api.hypot, "a: ", "b: "); break;
        case 7: unary(api.round, "x: "); break;
        case 8: unary(api.floor, "x: "); break;
        case 9: unary(api.ceil, "x: "); break;
        case 10: unary(api.trunc, "x: "); break;
        case 11: unary(api.frac, "x: "); break;
        default: std::cout << "  Invalid choice.\n";
    }
}

void menuConstants(const Api& api)
{
    static const char* const kNames[NIM_CONST_COUNT] = {
        "PI", "TAU", "E", "SQRT2", "SQRT3", "LN2",
        "LN10", "LOG2E", "LOG10E", "PHI", "EULER_MASCHERONI"
    };

    std::cout << "\n";
    for (int i = 0; i < NIM_CONST_COUNT; ++i)
    {
        std::cout << std::setw(2) << (i + 1) << ". " << std::setw(18) << std::left
                  << kNames[i] << std::right << std::setprecision(17)
                  << api.constant(i) << "\n";
    }
}

void menuSettings(const Api& api)
{
    static const char* const kModes[] = { "Radians", "Degrees", "Gradians" };

    std::cout << "\nAngular mode: " << kModes[api.getMode()] << "\n"
                 "1 radians  2 degrees  3 gradians  0 back\n"
                 "Select: ";

    int choice = -1;
    if (!(std::cin >> choice))
    {
        std::cin.clear();
        std::cin.ignore(1000, '\n');
        return;
    }
    if (choice == 0)
    {
        return;
    }
    if (choice >= 1 && choice <= 3)
    {
        if (api.setMode(choice - 1) == 0)
        {
            std::cout << "  Angle mode set to " << kModes[choice - 1] << ".\n";
        }
        else
        {
            showError();
        }
        return;
    }
    std::cout << "  Invalid choice.\n";
}

/* Blocks until a key is pressed, so a result stays readable before the menu
 * redraws. Uses the console directly when one is attached; when stdin is piped
 * (scripted runs, CI) it falls back to reading a line so automated input still
 * advances. */
void pauseForAnyKey()
{
    std::cout << "\n  Press any key to continue...";
    std::cout.flush();

    if (GetConsoleWindow() != nullptr)
    {
        /* Drop any newline still queued from the preceding std::cin >> read so
         * the wait genuinely waits for a fresh key. */
        FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
        (void)_getch();
        std::cout << "\n";
        return;
    }

    /* Piped stdin (scripted or CI runs): consume one line so automation can
     * advance the flow. */
    std::string line;
    std::getline(std::cin, line);
    std::cout << "\n";
}

const char* modeName(int mode)
{
    switch (mode)
    {
        case NIM_ANGLE_DEGREES:  return "deg";
        case NIM_ANGLE_GRADIANS: return "grad";
        default:                 return "rad";
    }
}

} // namespace

int main()
{
    SetConsoleTitleA("NimMath Scientific Calculator");
    std::cout << std::setprecision(15);

    Api api;
    if (!loadApi(api))
    {
        std::cout << "Startup aborted.\n";
        return 1;
    }
    g_api = &api;

    bool running = true;
    while (running)
    {
        std::cout << "\n========== NimMath Scientific Calculator ==========\n"
                     " 1. Basic Arithmetic\n"
                     " 2. Powers and Roots\n"
                     " 3. Trigonometry\n"
                     " 4. Hyperbolic Functions\n"
                     " 5. Logarithms\n"
                     " 6. Factorials and Combinatorics\n"
                     " 7. Number Theory\n"
                     " 8. Statistics\n"
                     " 9. Special Functions\n"
                     "10. Mathematical Constants\n"
                     "11. Angle Mode Settings\n"
                     "12. Exit\n"
                     "===================================================\n"
                  << "Angle mode: " << modeName(api.getMode())
                  << "\nSelect category: ";

        int choice = 0;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(1000, '\n');
            std::cout << "Invalid input.\n";
            continue;
        }

        switch (choice)
        {
            case 1:  menuBasic(api); break;
            case 2:  menuPowers(api); break;
            case 3:  menuTrig(api); break;
            case 4:  menuHyperbolic(api); break;
            case 5:  menuLogs(api); break;
            case 6:  menuCombinatorics(api); break;
            case 7:  menuNumberTheory(api); break;
            case 8:  menuStatistics(api); break;
            case 9:  menuSpecial(api); break;
            case 10: menuConstants(api); break;
            case 11: menuSettings(api); break;
            case 12: running = false; break;
            default:
                std::cout << "Invalid category.\n";
                pauseForAnyKey();
                continue;
        }

        if (running)
        {
            pauseForAnyKey();
        }
    }

    FreeLibrary(api.module);
    std::cout << "\nNimMath DLL unloaded.\n";
    return 0;
}