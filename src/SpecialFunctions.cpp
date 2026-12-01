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

/* Abramowitz & Stegun 7.1.26; |error| < 1.5e-7. Good enough for a calculator
 * display and far simpler than a rational minimax fit. */
double erfApprox(double x)
{
    const double sign = std::copysign(1.0, x);
    const double ax = std::fabs(x);
    const double t = 1.0 / (1.0 + 0.3275911 * ax);
    const double poly = t * (0.254829592 +
                             t * (-0.284496736 +
                                  t * (1.421413741 +
                                       t * (-1.453152027 + t * 1.061405429))));
    return sign * (1.0 - poly * std::exp(-ax * ax));
}

/* Newton refinement of erf's inverse from a rational initial guess. */
double erfInvApprox(double p)
{
    if (p == 0.0)
    {
        return 0.0;
    }

    const double sign = std::copysign(1.0, p);
    const double ap = std::fabs(p);
    Require(ap < 1.0, NIM_ERR_DOMAIN);

    /* Initial guess (Winitzki-style logistic bound). */
    const double ln1m = std::log(1.0 - ap);
    const double ln1p = std::log(1.0 + ap);
    const double t = 2.0 / (kPi * ln1m + std::sqrt(ln1m * ln1m - 4.0 * ln1p));
    const double guess = std::sqrt(-t) * 1.0;

    /* Two Newton steps on erf(x) - ap. */
    double x = std::fabs(guess);
    constexpr double kTwoOverSqrtPi = 1.1283791670955125738961589031215;
    for (int step = 0; step < 6; ++step)
    {
        const double residual = erfApprox(x) - ap;
        const double slope = kTwoOverSqrtPi * std::exp(-x * x);
        if (slope == 0.0)
        {
            break;
        }
        x -= residual / slope;
    }
    return sign * x;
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

/* Bessel J of the first kind, integer order, by the stable downward recurrence
 * normalised with Miller's algorithm. Evaluated in long double. */
long double BesselJ(int order, double x)
{
    const int n = std::abs(order);
    const long double ax = std::fabs(static_cast<long double>(x));

    if (ax < 1e-12L)
    {
        return (n == 0) ? 1.0L : 0.0L;
    }

    const int start = n + static_cast<int>(20.0L + 1.5L * std::sqrt(n + ax));
    long double sum = 0.0L;
    long double previous = 0.0L;
    long double current = 1e-30L;

    for (int k = start; k > 0; --k)
    {
        const long double next = (2.0L * k / ax) * current - previous;
        previous = current;
        current = next;
        if (std::fabs(current) > 1e300L)
        {
            /* Renormalise to stay below overflow. */
            current *= 1e-300L;
            previous *= 1e-300L;
            sum *= 1e-300L;
        }
        if (k % 2 == 0)
        {
            sum += current;
        }
    }

    const long double result = current / sum;
    return (order < 0 && (n % 2 == 1)) ? -result : result;
}

/* Hypot is a scaled sqrt: no overflow in a*a and no underflow in b*b. */
double Hypot(double a, double b)
{
    return std::hypot(a, b);
}

} // namespace nim