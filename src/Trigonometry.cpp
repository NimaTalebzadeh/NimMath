#include "NimMathInternal.h"

namespace nim
{

namespace
{

/* Distance from the reduced angle to the nearest odd multiple of pi/2. Poles
 * are tested on the angle, never on a function value: a tiny non-zero angle has
 * a tiny sine but is not a pole. */
bool atTangentPole(double radians) noexcept
{
    double r = std::fabs(std::fmod(radians, kTwoPi));
    if (r > kTwoPi - kHalfPi)
    {
        r = kTwoPi - r; /* fold into [0, pi] */
    }
    return std::fabs(r - kHalfPi) <= 1e-13;
}

/* Test for multiples of pi: the poles of cot and csc. */
bool atZeroOrPi(double radians) noexcept
{
    const double r = std::fabs(std::fmod(radians, kTwoPi));
    return r <= 1e-13 || std::fabs(r - kPi) <= 1e-13;
}

} // namespace

double Sin(double x)
{
    return std::sin(toRadians(x));
}

double Cos(double x)
{
    return std::cos(toRadians(x));
}

double Tan(double x)
{
    const double radians = toRadians(x);
    Require(!atTangentPole(radians), NIM_ERR_DOMAIN);
    return std::tan(radians);
}

double Cot(double x)
{
    const double radians = toRadians(x);
    Require(!atZeroOrPi(radians), NIM_ERR_DOMAIN);
    return 1.0 / std::tan(radians);
}

double Sec(double x)
{
    const double radians = toRadians(x);
    Require(!atTangentPole(radians), NIM_ERR_DOMAIN);
    return 1.0 / std::cos(radians);
}

double Csc(double x)
{
    const double radians = toRadians(x);
    Require(!atZeroOrPi(radians), NIM_ERR_DOMAIN);
    return 1.0 / std::sin(radians);
}

double ArcSin(double x)
{
    Require(x >= -1.0 && x <= 1.0, NIM_ERR_DOMAIN);
    return fromRadians(std::asin(x));
}

double ArcCos(double x)
{
    Require(x >= -1.0 && x <= 1.0, NIM_ERR_DOMAIN);
    return fromRadians(std::acos(x));
}

double ArcTan(double x)
{
    return fromRadians(std::atan(x));
}

/* atan(1/x) with quadrant correction, so the result stays in (0, pi). */
double ArcCot(double x)
{
    if (x == 0.0)
    {
        return fromRadians(kHalfPi);
    }
    const double base = std::atan(1.0 / x);
    return fromRadians(x < 0.0 ? base + kPi : base);
}

double ArcSec(double x)
{
    Require(x <= -1.0 || x >= 1.0, NIM_ERR_DOMAIN);
    return fromRadians(std::acos(1.0 / x));
}

double ArcCsc(double x)
{
    Require(x <= -1.0 || x >= 1.0, NIM_ERR_DOMAIN);
    return fromRadians(std::asin(1.0 / x));
}

double ArcTan2(double y, double x)
{
    Require(!(x == 0.0 && y == 0.0), NIM_ERR_DOMAIN);
    return fromRadians(std::atan2(y, x));
}

} // namespace nim