#include "NimMathInternal.h"

namespace nim
{

namespace
{

/* (a * b) % m without overflowing 64 bits. m is assumed nonzero. */
unsigned long long mulMod(unsigned long long a, unsigned long long b,
                          unsigned long long m) noexcept
{
    if (m <= 0xFFFFFFFFull)
    {
        return (a * b) % m;
    }

    unsigned long long result = 0;
    a %= m;
    while (b > 0)
    {
        if (b & 1ull)
        {
            result = (result >= m - a) ? result - (m - a) : result + a;
        }
        a = (a >= m - a) ? a - (m - a) : a + a;
        b >>= 1;
    }
    return result;
}

/* Deterministic Miller-Rabin over the first twelve primes: exact for every
 * value below 2^64. */
bool millerRabin(unsigned long long n) noexcept
{
    if (n < 2ull)
    {
        return false;
    }

    static constexpr unsigned long long kBase[] = {
        2ull, 3ull, 5ull, 7ull, 11ull, 13ull, 17ull, 19ull, 23ull, 29ull, 31ull, 37ull
    };

    for (unsigned long long p : kBase)
    {
        if (n % p == 0)
        {
            return n == p;
        }
    }

    unsigned long long d = n - 1;
    unsigned int s = 0;
    while ((d & 1ull) == 0)
    {
        d >>= 1;
        ++s;
    }

    for (unsigned long long a : kBase)
    {
        unsigned long long x = 1;
        unsigned long long base = a;
        unsigned long long exp = d;
        while (exp > 0)
        {
            if (exp & 1ull)
            {
                x = mulMod(x, base, n);
            }
            base = mulMod(base, base, n);
            exp >>= 1;
        }

        if (x == 1ull || x == n - 1)
        {
            continue;
        }

        bool composite = true;
        for (unsigned int r = 1; r < s; ++r)
        {
            x = mulMod(x, x, n);
            if (x == n - 1)
            {
                composite = false;
                break;
            }
        }
        if (composite)
        {
            return false;
        }
    }
    return true;
}

} // namespace

unsigned long long gcd(unsigned long long a, unsigned long long b) noexcept
{
    while (b != 0)
    {
        const unsigned long long t = a % b;
        a = b;
        b = t;
    }
    return a;
}

bool isPrime(unsigned long long n)
{
    return millerRabin(n);
}

int IsPrime(unsigned long long n)
{
    return isPrime(n) ? 1 : 0;
}

unsigned int PrimeFactors(unsigned long long n, unsigned long long* out,
                          unsigned int capacity)
{
    Require(out != nullptr, NIM_ERR_INVALID_ARGUMENT);
    Require(n >= 2, NIM_ERR_INVALID_ARGUMENT);

    unsigned int count = 0;

    auto emit = [&](unsigned long long factor)
    {
        Require(count < capacity, NIM_ERR_INVALID_ARGUMENT);
        out[count++] = factor;
        while (n % factor == 0)
        {
            n /= factor;
        }
    };

    for (unsigned long long p = 2; p * p <= n; ++p)
    {
        if (n % p == 0)
        {
            emit(p);
        }
    }
    if (n > 1)
    {
        emit(n);
    }
    return count;
}

unsigned long long NextPrime(unsigned long long n)
{
    Require(n < std::numeric_limits<unsigned long long>::max() - 1,
            NIM_ERR_NO_SOLUTION);

    unsigned long long candidate = (n < 2) ? 2 : n + 1;
    if (candidate > 2 && (candidate & 1ull) == 0)
    {
        ++candidate;
    }
    while (true)
    {
        if (isPrime(candidate))
        {
            return candidate;
        }
        Require(candidate <= std::numeric_limits<unsigned long long>::max() - 2,
                NIM_ERR_NO_SOLUTION);
        candidate += 2;
    }
}

unsigned long long PreviousPrime(unsigned long long n)
{
    Require(n > 2, NIM_ERR_NO_SOLUTION);

    unsigned long long candidate = n - 1;
    if ((candidate & 1ull) == 0)
    {
        --candidate;
    }
    while (candidate >= 3)
    {
        if (isPrime(candidate))
        {
            return candidate;
        }
        candidate -= 2;
    }
    return 2;
}

int IsDivisible(unsigned long long a, unsigned long long b)
{
    Require(b != 0, NIM_ERR_DIVISION_BY_ZERO);
    return (a % b == 0) ? 1 : 0;
}

unsigned long long ModPow(unsigned long long base, unsigned long long exponent,
                          unsigned long long modulus)
{
    Require(modulus != 0, NIM_ERR_DIVISION_BY_ZERO);

    unsigned long long result = 1;
    base %= modulus;
    while (exponent > 0)
    {
        if (exponent & 1ull)
        {
            result = mulMod(result, base, modulus);
        }
        base = mulMod(base, base, modulus);
        exponent >>= 1;
    }
    return result % modulus;
}

/* Extended Euclid; returns the inverse of a modulo m, or fails when the two are
 * not coprime. */
unsigned long long ModInverse(unsigned long long a, unsigned long long modulus)
{
    Require(modulus != 0, NIM_ERR_DIVISION_BY_ZERO);

    long long oldR = static_cast<long long>(a % modulus);
    long long r = static_cast<long long>(modulus);
    long long oldS = 1, s = 0;

    while (r != 0)
    {
        const long long q = oldR / r;

        const long long nextR = oldR - q * r;
        oldR = r;
        r = nextR;

        const long long nextS = oldS - q * s;
        oldS = s;
        s = nextS;
    }

    Require(oldR == 1, NIM_ERR_NO_SOLUTION);
    return static_cast<unsigned long long>(
        ((oldS % static_cast<long long>(modulus)) + static_cast<long long>(modulus)) %
        static_cast<long long>(modulus));
}

/* Euler's totient from the prime factorisation. */
unsigned long long Totient(unsigned long long n)
{
    if (n == 0 || n == 1)
    {
        return n;
    }

    unsigned long long result = n;
    unsigned long long remaining = n;

    for (unsigned long long p = 2; p <= remaining / p; ++p)
    {
        if (remaining % p == 0)
        {
            while (remaining % p == 0)
            {
                remaining /= p;
            }
            result -= result / p;
        }
    }
    if (remaining > 1)
    {
        result -= result / remaining;
    }
    return result;
}

} // namespace nim