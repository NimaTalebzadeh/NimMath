#include "NimMathInternal.h"

namespace nim
{

double Sinh(double x)
{
    return std::sinh(x);
}

double Cosh(double x)
{
    return std::cosh(x);
}

double Tanh(double x)
{
    return std::tanh(x);
}

/* 1/tanh(x); a pole at 0. */
double Coth(double x)
{
    Require(x != 0.0, NIM_ERR_DIVISION_BY_ZERO);
    return 1.0 / std::tanh(x);
}

/* 1/cosh(x); cosh is never zero, so this is total. */
double Sech(double x)
{
    return 1.0 / std::cosh(x);
}

/* 1/sinh(x); a pole at 0. */
double Csch(double x)
{
    Require(x != 0.0, NIM_ERR_DIVISION_BY_ZERO);
    return 1.0 / std::sinh(x);
}

double Asinh(double x)
{
    return std::asinh(x);
}

double Acosh(double x)
{
    Require(x >= 1.0, NIM_ERR_DOMAIN);
    return std::acosh(x);
}

double Atanh(double x)
{
    Require(x > -1.0 && x < 1.0, NIM_ERR_DOMAIN);
    return std::atanh(x);
}

/* artanh(1/x), valid for |x| > 1. */
double Acoth(double x)
{
    Require(std::fabs(x) > 1.0, NIM_ERR_DOMAIN);
    return std::atanh(1.0 / x);
}

/* arsech(x) = arcosh(1/x), valid for 0 < x <= 1. */
double Asech(double x)
{
    Require(x > 0.0 && x <= 1.0, NIM_ERR_DOMAIN);
    return std::acosh(1.0 / x);
}

/* arcsch(x) = arsinh(1/x), for x != 0. */
double Acsch(double x)
{
    Require(x != 0.0, NIM_ERR_DIVISION_BY_ZERO);
    return std::asinh(1.0 / x);
}

} // namespace nim