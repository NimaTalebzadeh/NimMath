#include "NimMathInternal.h"

namespace nim
{

namespace
{

/* Continued fraction for the incomplete gamma Q(a,x) (modified Lentz). */
double gammaContinuedFraction(double a, double x)
{
    constexpr double kTiny = 1e-300;
    constexpr int kMaxIter = 1000;
    constexpr double kEps = 1e-16;

    double b = x + 1.0 - a;
    double c = 1.0 / kTiny;
    double d = 1.0 / b;
    double h = d;

    for (int i = 1; i <= kMaxIter; ++i)
    {
        const double an = -static_cast<double>(i) * (static_cast<double>(i) - a);
        b += 2.0;
        d = an * d + b;
        if (std::fabs(d) < kTiny) d = kTiny;
        c = b + an / c;
        if (std::fabs(c) < kTiny) c = kTiny;
        d = 1.0 / d;
        const double del = d * c;
        h *= del;
        if (std::fabs(del - 1.0) < kEps)
        {
            break;
        }
    }
    return h;
}

/* Series for the incomplete gamma P(a,x), used when x < a + 1. */
double gammaSeries(double a, double x)
{
    constexpr int kMaxIter = 1000;
    constexpr double kEps = 1e-16;

    double ap = a;
    double del = 1.0 / a;
    double sum = del;
    for (int n = 1; n <= kMaxIter; ++n)
    {
        ap += 1.0;
        del *= x / ap;
        sum += del;
        if (std::fabs(del) < std::fabs(sum) * kEps)
        {
            break;
        }
    }
    return sum * std::exp(-x + a * std::log(x) - LogGamma(a));
}

/* Continued fraction for the incomplete beta (modified Lentz). */
double betaContinuedFraction(double a, double b, double x)
{
    constexpr double kTiny = 1e-300;
    constexpr int kMaxIter = 1000;
    constexpr double kEps = 1e-16;

    const double qab = a + b;
    const double qap = a + 1.0;
    const double qam = a - 1.0;

    double c = 1.0;
    double d = 1.0 - qab * x / qap;
    if (std::fabs(d) < kTiny) d = kTiny;
    d = 1.0 / d;
    double h = d;

    for (int m = 1; m <= kMaxIter; ++m)
    {
        const double m2 = 2.0 * m;

        double aa = m * (b - m) * x / ((qam + m2) * (a + m2));
        d = 1.0 + aa * d;
        if (std::fabs(d) < kTiny) d = kTiny;
        c = 1.0 + aa / c;
        if (std::fabs(c) < kTiny) c = kTiny;
        d = 1.0 / d;
        h *= d * c;

        aa = -(a + m) * (qab + m) * x / ((a + m2) * (qap + m2));
        d = 1.0 + aa * d;
        if (std::fabs(d) < kTiny) d = kTiny;
        c = 1.0 + aa / c;
        if (std::fabs(c) < kTiny) c = kTiny;
        d = 1.0 / d;
        const double del = d * c;
        h *= del;
        if (std::fabs(del - 1.0) < kEps)
        {
            break;
        }
    }
    return h;
}

/* Bisection root finder; robust and adequate for distribution inverses. */
template <class Fn>
double bisect(Fn&& fn, double lo, double hi, int iterations = 200)
{
    double flo = fn(lo);
    for (int i = 0; i < iterations; ++i)
    {
        const double mid = 0.5 * (lo + hi);
        const double fmid = fn(mid);
        if (fmid == 0.0)
        {
            return mid;
        }
        if ((flo < 0.0) == (fmid < 0.0))
        {
            lo = mid;
            flo = fmid;
        }
        else
        {
            hi = mid;
        }
    }
    return 0.5 * (lo + hi);
}

} // namespace

double LogBeta(double a, double b)
{
    Require(a > 0.0 && b > 0.0, NIM_ERR_DOMAIN);
    return LogGamma(a) + LogGamma(b) - LogGamma(a + b);
}

double Beta(double a, double b)
{
    Require(a > 0.0 && b > 0.0, NIM_ERR_DOMAIN);
    const double result = std::exp(LogBeta(a, b));
    Require(std::isfinite(result), NIM_ERR_OVERFLOW);
    return result;
}

double IncompleteGamma(double a, double x)
{
    Require(a > 0.0, NIM_ERR_DOMAIN);
    Require(x >= 0.0, NIM_ERR_DOMAIN);
    if (x == 0.0)
    {
        return 0.0;
    }

    if (x < a + 1.0)
    {
        return gammaSeries(a, x);
    }
    return 1.0 - IncompleteGammaUpper(a, x);
}

double IncompleteGammaUpper(double a, double x)
{
    Require(a > 0.0, NIM_ERR_DOMAIN);
    Require(x >= 0.0, NIM_ERR_DOMAIN);
    if (x == 0.0)
    {
        return 1.0;
    }

    if (x < a + 1.0)
    {
        return 1.0 - gammaSeries(a, x);
    }
    return std::exp(-x + a * std::log(x) - LogGamma(a)) * gammaContinuedFraction(a, x);
}

/* Regularised incomplete beta I_x(a,b). */
double IncompleteBeta(double a, double b, double x)
{
    Require(a > 0.0 && b > 0.0, NIM_ERR_DOMAIN);
    Require(x >= 0.0 && x <= 1.0, NIM_ERR_DOMAIN);
    if (x == 0.0) return 0.0;
    if (x == 1.0) return 1.0;

    const double front = std::exp(a * std::log(x) + b * std::log1p(-x) - LogBeta(a, b));
    /* Use the continued fraction that converges fastest. */
    if (x < (a + 1.0) / (a + b + 2.0))
    {
        return front * betaContinuedFraction(a, b, x) / a;
    }
    return 1.0 - front * betaContinuedFraction(b, a, 1.0 - x) / b;
}

/* Legendre polynomial by recurrence: (n+1)P = (2n+1)xP - nP. */
double LegendreP(int n, double x)
{
    Require(n >= 0, NIM_ERR_INVALID_ARGUMENT);
    Require(x >= -1.0 && x <= 1.0, NIM_ERR_DOMAIN);

    if (n == 0) return 1.0;
    if (n == 1) return x;

    double p0 = 1.0;
    double p1 = x;
    for (int k = 2; k <= n; ++k)
    {
        const double p2 = ((2.0 * k - 1.0) * x * p1 - (k - 1.0) * p0) / k;
        p0 = p1;
        p1 = p2;
    }
    return p1;
}

double SphericalBesselJ(int n, double x)
{
    Require(n >= 0, NIM_ERR_INVALID_ARGUMENT);
    if (x == 0.0)
    {
        return (n == 0) ? 1.0 : 0.0;
    }

    /* j0 = sin(x)/x, j1 = sin(x)/x^2 - cos(x)/x, then the up-recurrence. */
    double j0 = std::sin(x) / x;
    if (n == 0) return j0;

    double j1 = std::sin(x) / (x * x) - std::cos(x) / x;
    if (n == 1) return j1;

    for (int k = 1; k < n; ++k)
    {
        const double j2 = (2.0 * k + 1.0) / x * j1 - j0;
        j0 = j1;
        j1 = j2;
    }
    return j1;
}

double SphericalBesselY(int n, double x)
{
    Require(n >= 0, NIM_ERR_INVALID_ARGUMENT);
    Require(x != 0.0, NIM_ERR_DIVISION_BY_ZERO);

    /* y0 = -cos(x)/x, y1 = -cos(x)/x^2 - sin(x)/x. */
    const double y0 = -std::cos(x) / x;
    if (n == 0) return y0;

    const double y1 = -std::cos(x) / (x * x) - std::sin(x) / x;
    if (n == 1) return y1;

    double a = y0;
    double b = y1;
    for (int k = 1; k < n; ++k)
    {
        const double c = (2.0 * k + 1.0) / x * b - a;
        a = b;
        b = c;
    }
    return b;
}

/* ---------------------------------------------------------- distributions */

double NormPDF(double x)
{
    return 0.398942280401432677939946059934381868 * std::exp(-0.5 * x * x);
}

double NormCDF(double x)
{
    /* 0.5 * erfc(-x / sqrt(2)); accurate in both tails. */
    return 0.5 * std::erfc(-x * 0.707106781186547524400844362104849039);
}

double NormInv(double p)
{
    Require(p > 0.0 && p < 1.0, NIM_ERR_DOMAIN);
    /* p = 0.5 + 0.5*erf(z/sqrt2) => z = sqrt2 * erfInv(2p - 1). */
    return 1.41421356237309504880168872420969808 * ErfInv(2.0 * p - 1.0);
}

double ChiSquareCDF(double x, double dof)
{
    Require(dof > 0.0, NIM_ERR_DOMAIN);
    Require(x >= 0.0, NIM_ERR_DOMAIN);
    return IncompleteGamma(0.5 * dof, 0.5 * x);
}

double ChiSquareInv(double p, double dof)
{
    Require(p >= 0.0 && p <= 1.0, NIM_ERR_DOMAIN);
    Require(dof > 0.0, NIM_ERR_DOMAIN);
    if (p == 0.0) return 0.0;

    /* Bracket from near zero to a generous upper bound, then bisect. */
    double hi = dof + 10.0 * std::sqrt(2.0 * dof) + 100.0;
    while (ChiSquareCDF(hi, dof) < p && hi < 1e15)
    {
        hi *= 2.0;
    }
    return bisect([&](double x) { return ChiSquareCDF(x, dof) - p; }, 0.0, hi);
}

double TCDF(double t, double dof)
{
    Require(dof > 0.0, NIM_ERR_DOMAIN);

    /* I_{dof/(dof+t^2)}(dof/2, 1/2) is the two-tail probability; halve it
     * for the lower tail and mirror for negative t. */
    const double x = dof / (dof + t * t);
    const double tail = 0.5 * IncompleteBeta(0.5 * dof, 0.5, x);
    return (t >= 0.0) ? 1.0 - tail : tail;
}

double TInv(double p, double dof)
{
    Require(p > 0.0 && p < 1.0, NIM_ERR_DOMAIN);
    Require(dof > 0.0, NIM_ERR_DOMAIN);

    if (p == 0.5) return 0.0;
    const double target = p;
    double lo = -1e6, hi = 1e6;
    return bisect([&](double t) { return TCDF(t, dof) - target; }, lo, hi);
}

double FCDF(double x, double d1, double d2)
{
    Require(d1 > 0.0 && d2 > 0.0, NIM_ERR_DOMAIN);
    Require(x >= 0.0, NIM_ERR_DOMAIN);
    return IncompleteBeta(0.5 * d1, 0.5 * d2, d1 * x / (d1 * x + d2));
}

double FInv(double p, double d1, double d2)
{
    Require(p > 0.0 && p < 1.0, NIM_ERR_DOMAIN);
    Require(d1 > 0.0 && d2 > 0.0, NIM_ERR_DOMAIN);

    double hi = 1.0;
    while (FCDF(hi, d1, d2) < p && hi < 1e12)
    {
        hi *= 2.0;
    }
    return bisect([&](double x) { return FCDF(x, d1, d2) - p; }, 0.0, hi);
}

/* -------------------------------------------------------------------- misc */

double Sinc(double x)
{
    if (x == 0.0)
    {
        return 1.0;
    }
    return std::sin(x) / x;
}

double SumOfSquares(std::span<const double> values)
{
    Require(!values.empty(), NIM_ERR_EMPTY_INPUT);
    double total = 0.0;
    for (double v : values)
    {
        total += v * v;
    }
    return total;
}

double DotProduct(std::span<const double> a, std::span<const double> b)
{
    Require(a.size() == b.size(), NIM_ERR_INVALID_ARGUMENT);
    Require(!a.empty(), NIM_ERR_EMPTY_INPUT);
    double total = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i)
    {
        total += a[i] * b[i];
    }
    return total;
}

double MeanAbsoluteDeviation(std::span<const double> values)
{
    Require(!values.empty(), NIM_ERR_EMPTY_INPUT);
    double mean = 0.0;
    for (double v : values)
    {
        mean += v;
    }
    mean /= static_cast<double>(values.size());

    double total = 0.0;
    for (double v : values)
    {
        total += std::fabs(v - mean);
    }
    return total / static_cast<double>(values.size());
}

/* ----------------------------------------------------------------- complex */

NimComplex ComplexAdd(NimComplex a, NimComplex b)
{
    return { a.re + b.re, a.im + b.im };
}

NimComplex ComplexSub(NimComplex a, NimComplex b)
{
    return { a.re - b.re, a.im - b.im };
}

NimComplex ComplexMul(NimComplex a, NimComplex b)
{
    return { a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re };
}

NimComplex ComplexDiv(NimComplex a, NimComplex b)
{
    const double norm = b.re * b.re + b.im * b.im;
    Require(norm != 0.0, NIM_ERR_DIVISION_BY_ZERO);
    return { (a.re * b.re + a.im * b.im) / norm,
             (a.im * b.re - a.re * b.im) / norm };
}

double ComplexAbs(NimComplex a)
{
    return std::hypot(a.re, a.im);
}

double ComplexArg(NimComplex a)
{
    return std::atan2(a.im, a.re);
}

} // namespace nim