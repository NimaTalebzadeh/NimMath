#include "NimMathInternal.h"

namespace nim
{

double Add(double a, double b)
{
    return a + b;
}

double Subtract(double a, double b)
{
    return a - b;
}

double Multiply(double a, double b)
{
    return a * b;
}

double Divide(double a, double b)
{
    Require(b != 0.0, NIM_ERR_DIVISION_BY_ZERO);
    return a / b;
}

double Modulo(double a, double b)
{
    Require(b != 0.0, NIM_ERR_DIVISION_BY_ZERO);
    return std::fmod(a, b);
}

double Abs(double x)
{
    return std::fabs(x);
}

double Negate(double x)
{
    return -x;
}

double Reciprocal(double x)
{
    Require(x != 0.0, NIM_ERR_DIVISION_BY_ZERO);
    return 1.0 / x;
}

double Minimum(double a, double b)
{
    Require(!std::isnan(a) && !std::isnan(b), NIM_ERR_INVALID_ARGUMENT);
    return a < b ? a : b;
}

double Maximum(double a, double b)
{
    Require(!std::isnan(a) && !std::isnan(b), NIM_ERR_INVALID_ARGUMENT);
    return a > b ? a : b;
}

double Clamp(double x, double lo, double hi)
{
    Require(!std::isnan(x), NIM_ERR_INVALID_ARGUMENT);
    Require(lo <= hi, NIM_ERR_INVALID_ARGUMENT);
    return std::clamp(x, lo, hi);
}

double Sign(double x)
{
    Require(!std::isnan(x), NIM_ERR_INVALID_ARGUMENT);
    if (x > 0.0) return 1.0;
    if (x < 0.0) return -1.0;
    return x; /* keeps the sign of zero */
}

/* IEEE 754 remainder: result lies in [-|b|/2, |b|/2]. */
double Remainder(double a, double b)
{
    Require(b != 0.0, NIM_ERR_DIVISION_BY_ZERO);
    return std::remainder(a, b);
}

} // namespace nim