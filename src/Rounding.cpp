#include "NimMathInternal.h"

namespace nim
{

double Floor(double x)
{
    return std::floor(x);
}

double Ceil(double x)
{
    return std::ceil(x);
}

/* Round half away from zero, the convention a calculator user expects. */
double Round(double x)
{
    return std::round(x);
}

double Truncate(double x)
{
    return std::trunc(x);
}

double FractionalPart(double x)
{
    return x - std::trunc(x);
}

double DegreesToRadians(double x)
{
    return x * kRadPerDeg;
}

double RadiansToDegrees(double x)
{
    return x * kDegPerRad;
}

/* Splits degrees into whole degrees, minutes and seconds. The degree part keeps
 * the sign; minutes and seconds are non-negative magnitudes. */
double DegreesToDms(double degrees, int* minutes, double* seconds)
{
    Require(minutes != nullptr && seconds != nullptr, NIM_ERR_INVALID_ARGUMENT);

    const double magnitude = std::fabs(degrees);
    const double wholeDegrees = std::floor(magnitude);
    const double fractionalMinutes = (magnitude - wholeDegrees) * 60.0;
    const double wholeMinutes = std::floor(fractionalMinutes);

    *minutes = static_cast<int>(wholeMinutes);
    *seconds = (fractionalMinutes - wholeMinutes) * 60.0;

    return std::copysign(wholeDegrees, degrees);
}

double DmsToDegrees(double degrees, int minutes, double seconds)
{
    Require(minutes >= 0 && minutes < 60, NIM_ERR_INVALID_ARGUMENT);
    Require(seconds >= 0.0 && seconds < 60.0, NIM_ERR_INVALID_ARGUMENT);

    const double magnitude = std::fabs(degrees) + minutes / 60.0 + seconds / 3600.0;
    return std::copysign(magnitude, degrees);
}

} // namespace nim