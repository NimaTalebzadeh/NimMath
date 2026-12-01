#include "NimMathInternal.h"

namespace nim
{

namespace
{

/* Overflow-checked 64-bit signed multiply. */
long long mulChecked(long long a, long long b)
{
    if (a != 0 && (b > std::numeric_limits<long long>::max() / a ||
                   b < std::numeric_limits<long long>::min() / a))
    {
        Throw(NIM_ERR_OVERFLOW);
    }
    return a * b;
}

} // namespace

/* 21! is the largest factorial that fits in unsigned long long. Results are
 * returned as double; up to 170! fits the double range. */
double Factorial(unsigned int n)
{
    Require(n <= 170u, NIM_ERR_OVERFLOW);

    if (n <= 20u)
    {
        unsigned long long exact = 1;
        for (unsigned int i = 2; i <= n; ++i)
        {
            exact *= i;
        }
        return static_cast<double>(exact);
    }

    return std::tgamma(static_cast<double>(n) + 1.0);
}

/* n!! -- product of every second term down to 1 (or 2). */
double DoubleFactorial(unsigned int n)
{
    Require(n <= 300u, NIM_ERR_OVERFLOW);

    double result = 1.0;
    for (unsigned int i = n; i > 1; i -= 2)
    {
        result *= static_cast<double>(i);
        Require(std::isfinite(result), NIM_ERR_OVERFLOW);
    }
    return result;
}

double Permutations(unsigned int n, unsigned int k)
{
    Require(k <= n, NIM_ERR_INVALID_ARGUMENT);

    double result = 1.0;
    for (unsigned int i = 0; i < k; ++i)
    {
        result *= static_cast<double>(n - i);
        Require(std::isfinite(result), NIM_ERR_OVERFLOW);
    }
    return result;
}

/* Multiplicative form avoids the two large factorials, keeping intermediates
 * small; the division is exact at every step. */
double Combinations(unsigned int n, unsigned int k)
{
    Require(k <= n, NIM_ERR_INVALID_ARGUMENT);

    k = std::min(k, n - k);
    double result = 1.0;
    for (unsigned int i = 1; i <= k; ++i)
    {
        result *= static_cast<double>(n - k + i);
        result /= static_cast<double>(i);
        Require(std::isfinite(result), NIM_ERR_OVERFLOW);
    }
    return std::round(result);
}

double Binomial(unsigned int n, unsigned int k)
{
    return Combinations(n, k);
}

double Gcd(unsigned long long a, unsigned long long b)
{
    return static_cast<double>(gcd(a, b));
}

double Lcm(unsigned long long a, unsigned long long b)
{
    if (a == 0 || b == 0)
    {
        return 0.0;
    }

    const unsigned long long g = gcd(a, b);
    const unsigned long long reduced = a / g;
    Require(reduced <= std::numeric_limits<unsigned long long>::max() / b,
            NIM_ERR_OVERFLOW);
    return static_cast<double>(reduced * b);
}

/* Fast doubling: exact for every Fibonacci number representable in 64 bits. */
double Fibonacci(unsigned int n)
{
    auto fib = [](unsigned long long k) -> unsigned long long
    {
        unsigned long long a = 0, b = 1;
        for (int bit = 63; bit >= 0; --bit)
        {
            const unsigned long long c = a * ((b << 1) - a);
            const unsigned long long d = a * a + b * b;
            if ((k >> bit) & 1ull)
            {
                a = d;
                b = c + d;
            }
            else
            {
                a = c;
                b = d;
            }
        }
        return a;
    };

    Require(n <= 92u, NIM_ERR_OVERFLOW);
    return static_cast<double>(fib(n));
}

/* Exact integer power in 64 bits; rejects results that would not fit. */
double IntPow(long long base, unsigned int exponent)
{
    long long result = 1;
    long long factor = base;
    unsigned int power = exponent;

    while (power > 0)
    {
        if (power & 1u)
        {
            result = mulChecked(result, factor);
        }
        power >>= 1;
        if (power > 0)
        {
            factor = mulChecked(factor, factor);
        }
    }
    return static_cast<double>(result);
}

} // namespace nim