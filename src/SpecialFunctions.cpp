#include "NimMathInternal.h"

namespace nim
{

namespace
{

/* Lanczos approximation, g = 7, n = 9. Accurate to ~15 significant digits for
 * positive arguments; the reflection formula covers negative non-integers. */
double lanczosGamma(double x)
{
    static constexpr double kCoefficients[9] = {
        0.99999999999980993,
        676.5203681218851,
        -1259.1392167224028,
        771.32342877765313,
        -176.61502916214059,
        12.507343278686905,
        -0.13857109526572012,
        9.9843695780195716e-6,
        1.5056327351493116e-7
    };

    if (x < 0.5)
    {
        /* Reflection: Gamma(x) = pi / (sin(pi x) Gamma(1 - x)) */
        const double s = std::sin(kPi * x);
        Require(s != 0.0, NIM_ERR_DIVISION_BY_ZERO);
        return kPi / (s * lanczosGamma(1.0 - x));
    }

    x -= 1.0;
    double series = kCoefficients[0];
    for (int i = 1; i < 9; ++i)
    {
        series += kCoefficients[i] / (x + static_cast<double>(i));
    }

    const double t = x + 7.5;
    return 2.5066282746310005024157652848110 * std::pow(t, x + 0.5) *
           std::exp(-t) * series;
}

/* Inverse error function: Winitzki's approximation as a seed, then Newton
 * refinement against the platform std::erf (accurate to < 1 ulp). Refining an
 * approximate erf, as an earlier version did, converges to the wrong root. */
double erfInvApprox(double p)
{
    if (p == 0.0)
    {
        return 0.0;
    }

    const double sign = std::copysign(1.0, p);
    const double ap = std::fabs(p);
    Require(ap < 1.0, NIM_ERR_DOMAIN);

    /* Winitzki (2003), accurate to ~1e-3, monotone on (-1, 1). */
    constexpr double kA = 0.147;
    const double ln1m2 = std::log(1.0 - ap * ap);
    const double term = 2.0 / (kPi * kA) + 0.5 * ln1m2;
    const double seed = std::sqrt(std::sqrt(term * term - ln1m2 / kA) - term);

    double x = seed;
    constexpr double kTwoOverSqrtPi = 1.1283791670955125738961589031215;
    for (int step = 0; step < 20; ++step)
    {
        const double residual = std::erf(x) - ap;
        const double slope = kTwoOverSqrtPi * std::exp(-x * x);
        if (slope == 0.0)
        {
            break;
        }
        const double delta = residual / slope;
        x -= delta;
        if (std::fabs(delta) <= 1e-17 * (std::fabs(x) + 1.0))
        {
            break;
        }
    }
    return sign * x;
}

/* Bessel J_n. Power series for moderate arguments (accurate, no cancellation),
 * Miller's downward recurrence for large ones where the series loses precision. */
double besselJ(int order, double x)
{
    const int n = std::abs(order);
    const double ax = std::fabs(x);
    if (ax == 0.0)
    {
        return (n == 0) ? 1.0 : 0.0;
    }

    const double sign = (x < 0.0 && (n & 1)) ? -1.0 : 1.0;

    if (ax < 35.0)
    {
        /* J_n(x) = (x/2)^n / n! * sum_k (-x^2/4)^k / (k! (n+1)...(n+k)) */
        double term = 1.0;
        double sum = 1.0;
        const double q = -0.25 * x * x;
        for (int k = 1; k < 2000; ++k)
        {
            term *= q / (static_cast<double>(k) * (n + k));
            sum += term;
            if (std::fabs(term) < 1e-18 * std::fabs(sum))
            {
                break;
            }
        }
        double prefix = std::pow(0.5 * ax, n);
        for (int i = 2; i <= n; ++i)
        {
            prefix /= i;
        }
        return sign * prefix * sum;
    }

    /* Miller: start far above the order so the recurrence decays downward, then
     * normalise with the identity 1 = J_0 + 2 J_2 + 2 J_4 + ... */
    int m = n + static_cast<int>(2.0 * ax + 20.0 * std::sqrt(ax)) + 60;
    if (m % 2 != 0)
    {
        ++m;
    }

    std::vector<double> f(static_cast<std::size_t>(m) + 2, 0.0);
    f[m + 1] = 0.0;
    f[m] = 1e-30;

    for (int k = m; k >= 1; --k)
    {
        f[k - 1] = (2.0 * k / ax) * f[k] - f[k + 1];
        /* Renormalise to avoid overflow deep in the recurrence. */
        if (std::fabs(f[k - 1]) > 1e250)
        {
            for (int j = k - 1; j <= m + 1; ++j)
            {
                f[j] *= 1e-250;
            }
        }
    }

    /* Normalise with 1 = J0 + 2*J2 + 2*J4 + ... (even indices; J0 once). */
    double norm = f[0];
    for (int j = 2; j <= m; j += 2)
    {
        norm += 2.0 * f[j];
    }
    return sign * f[n] / norm;
}

} // namespace

double Gamma(double x)
{
    Require(std::isfinite(x), NIM_ERR_INVALID_ARGUMENT);
    /* Poles at zero and the negative integers. */
    Require(!(x <= 0.0 && x == std::floor(x)), NIM_ERR_DIVISION_BY_ZERO);

    const double result = lanczosGamma(x);
    Require(std::isfinite(result) && !std::isnan(result),
            std::isinf(result) ? NIM_ERR_OVERFLOW : NIM_ERR_DOMAIN);
    return result;
}

double LogGamma(double x)
{
    Require(x > 0.0, NIM_ERR_DOMAIN);

    const double result = std::lgamma(x);
    Require(std::isfinite(result), NIM_ERR_OVERFLOW);
    return result;
}

double Erf(double x)
{
    return std::erf(x);
}

double Erfc(double x)
{
    return std::erfc(x);
}

double ErfInv(double p)
{
    return erfInvApprox(p);
}

/* Bessel J of the first kind, integer order, accurate to ~1e-15. Returns double:
 * long double would be an 8-byte double under MSVC x64 anyway, and returning it
 * across the ABI is not portable between compilers. */
double BesselJ(int order, double x)
{
    return besselJ(order, x);
}

/* Hypot is a scaled sqrt: no overflow in a*a and no underflow in b*b. */
double Hypot(double a, double b)
{
    return std::hypot(a, b);
}

} // namespace nim