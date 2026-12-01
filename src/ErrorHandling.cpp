#include "NimMath.h"
#include "NimMathInternal.h"

extern "C"
{
    NIM_API NimErrorCode NIM_CALL NimMath_GetLastErrorCode(void)
    {
        return nim::LastError();
    }

    NIM_API const char* NIM_CALL NimMath_GetLastErrorMessage(void)
    {
        return nim::ErrorText(nim::LastError());
    }

    NIM_API void NIM_CALL NimMath_ClearLastError(void)
    {
        nim::Fresh();
    }
}