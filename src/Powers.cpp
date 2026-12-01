#include "NimMathInternal.h"

namespace nim
{

/* Negative bases with a non-integer exponent are complex-valued and rejected;
 * 0 raised to a negative power is a pole. */
double Power(double base, double exponent)
{
    requireFinite(base);
    requireFinite(exponent);
    Require(!(base == 0.0 && exponent < 0.0), NIM_ERR_DIVISION_BY_ZERO);
    Require(!(base < 0.0 && exponent != std::floor(exponent)), NIM_ERR_DOMAIN);

    errno = 0;
    const double result = std::pow(base, exponent);
    if (errno == ERANGE)
    {
        /* Overflow yields the mathematically correct +inf, not NaN: report the
         * condition without discarding the value. Underflow legitimately rounds
         * to zero and is reported the same way. */
        SetError(result == 0.0 ? NIM_ERR_UNDERFLOW : NIM_ERR_OVERFLOW);
    }
    return result;
}

double SquareRoot(double x)
{
    Require(x >= 0.0, NIM_ERR_DOMAIN);
    return std::sqrt(x);
}

/* Real cube root: defined for all reals, including negatives. */
double CubeRoot(double x)
{
    return std::cbrt(x);
}

/* Odd integer roots of negative numbers are real; even roots are not. */
double NthRoot(double x, double n)
{
    Require(n != 0.0, NIM_ERR_DIVISION_BY_ZERO);
    if (x < 0.0)
    {
        const double rounded = std::round(n);
        const bool odd = rounded == n &&
                         std::fmod(std::fabs(rounded), 2.0) == 1.0;
        Require(odd, NIM_ERR_DOMAIN);
        if (rounded == 3.0)
        {
            return std::cbrt(x); /* exact for perfect cubes */
        }
        return -std::pow(-x, 1.0 / n);
    }
    return std::pow(x, 1.0 / n);
}

double Square(double x)
{
    return x * x;
}

double Cube(double x)
{
    return x * x * x;
}

double Exp(double x)
{
    return checkedExp(x);
}

} // namespace nim