#include "NimMathInternal.h"

#include <numbers>

namespace nim
{

double GetConstant(int constantId)
{
    switch (constantId)
    {
        case NIM_CONST_PI:               return std::numbers::pi;
        case NIM_CONST_TAU:              return 2.0 * std::numbers::pi;
        case NIM_CONST_E:                return std::numbers::e;
        case NIM_CONST_SQRT2:            return std::numbers::sqrt2;
        case NIM_CONST_SQRT3:            return std::numbers::sqrt3;
        case NIM_CONST_LN2:              return std::numbers::ln2;
        case NIM_CONST_LN10:             return std::numbers::ln10;
        case NIM_CONST_LOG2E:            return std::numbers::log2e;
        case NIM_CONST_LOG10E:           return std::numbers::log10e;
        case NIM_CONST_PHI:              return std::numbers::phi;
        case NIM_CONST_EULER_MASCHERONI: return 0.57721566490153286060651209008240243;
        default:
            Throw(NIM_ERR_INVALID_ARGUMENT);
    }
}

} // namespace nim