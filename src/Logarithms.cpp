#include "NimMathInternal.h"

namespace nim
{

double Log(double x)
{
    Require(x > 0.0, NIM_ERR_DOMAIN);
    return std::log(x);
}

double Log10(double x)
{
    Require(x > 0.0, NIM_ERR_DOMAIN);
    return std::log10(x);
}

double Log2(double x)
{
    Require(x > 0.0, NIM_ERR_DOMAIN);
    return std::log2(x);
}

double LogBase(double x, double base)
{
    Require(x > 0.0, NIM_ERR_DOMAIN);
    Require(base > 0.0 && base != 1.0, NIM_ERR_DOMAIN);
    return std::log(x) / std::log(base);
}

double Exp10(double x)
{
    return checkedExp(x * 2.30258509299404568401799145468436421);
}

double Exp2(double x)
{
    return checkedExp(x * 0.693147180559945309417232121458176568);
}

/* Accurate for x near zero, where log(1 + x) loses all significance. */
double Log1p(double x)
{
    Require(x > -1.0, NIM_ERR_DOMAIN);
    return std::log1p(x);
}

/* Accurate for x near zero, where exp(x) - 1 loses all significance. */
double Expm1(double x)
{
    return std::expm1(x);
}

} // namespace nim