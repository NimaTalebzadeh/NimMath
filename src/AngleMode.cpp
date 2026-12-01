#include "NimMath.h"
#include "NimMathInternal.h"

extern "C"
{
    NIM_API int NIM_CALL NimMath_SetAngleMode(int mode)
    {
        nim::Fresh();
        if (!nim::IsValidAngleMode(mode))
        {
            nim::SetError(NIM_ERR_INVALID_ANGLE_MODE);
            return NIM_ERR_INVALID_ANGLE_MODE;
        }
        nim::AngleModeRef().store(mode, std::memory_order_relaxed);
        return 0;
    }

    NIM_API int NIM_CALL NimMath_GetAngleMode(void)
    {
        return nim::AngleModeRef().load(std::memory_order_relaxed);
    }

    NIM_API double NIM_CALL RadiansToDegrees(double x)
    {
        nim::Fresh();
        return x * 57.29577951308232087679815481410517;
    }

    NIM_API double NIM_CALL DegreesToRadians(double x)
    {
        nim::Fresh();
        return x * nim::DegreesToRadiansFactor();
    }

    NIM_API double NIM_CALL DegreesToDms(double degrees, int* minutes, double* seconds)
    {
        nim::Fresh();
        if (minutes == nullptr || seconds == nullptr)
        {
            return nim::Fail(NIM_ERR_INVALID_ARGUMENT);
        }

        const double magnitude = std::fabs(degrees);
        const double whole = std::floor(magnitude);
        const double fraction = (magnitude - whole) * 60.0;
        const double wholeMinutes = std::floor(fraction);

        *minutes = static_cast<int>(wholeMinutes);
        *seconds = (fraction - wholeMinutes) * 60.0;

        return std::copysign(whole, degrees);
    }

    NIM_API double NIM_CALL DmsToDegrees(double degrees, int minutes, double seconds)
    {
        nim::Fresh();
        if (minutes < 0 || minutes >= 60 || seconds < 0.0 || seconds >= 60.0)
        {
            return nim::Fail(NIM_ERR_INVALID_ARGUMENT);
        }

        const double magnitude =
            std::fabs(degrees) + minutes / 60.0 + seconds / 3600.0;

        return std::copysign(magnitude, degrees);
    }
}