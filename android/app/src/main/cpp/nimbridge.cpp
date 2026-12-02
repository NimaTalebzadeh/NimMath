/* JNI bridge between the Kotlin UI and the NimMath C ABI.
 *
 * The engine is compiled into this same .so (libnimmath.so), so no dynamic
 * loading is needed here; the Kotlin side calls these static JNI methods, which
 * forward straight into the extern "C" API declared in NimMath.h. Every call
 * returns the error code (0 = OK) out-param style through the returned value,
 * with results delivered via a small double array so NaN is preserved. */

#include <jni.h>

#include "NimMath.h"

#include <cmath>
#include <string>

namespace
{

/* Package is com.nimadev.nimmath, class NativeEngine. */
constexpr const char* kClass = "com/nimadev/nimmath/NativeEngine";

jstring ToJString(JNIEnv* env, const char* utf8)
{
    return env->NewStringUTF(utf8 ? utf8 : "");
}

} // namespace

extern "C"
{

/* double[] evaluate(String expr) -> [value, errorCode] */
JNIEXPORT jdoubleArray JNICALL
Java_com_nimadev_nimmath_NativeEngine_nativeEvaluate(JNIEnv* env, jclass, jstring expr)
{
    const char* text = expr ? env->GetStringUTFChars(expr, nullptr) : nullptr;
    const double value = NimMath_Evaluate(text);
    if (text)
    {
        env->ReleaseStringUTFChars(expr, text);
    }
    const int code = static_cast<int>(NimMath_GetLastErrorCode());

    jdouble out[2] = { value, static_cast<double>(code) };
    jdoubleArray result = env->NewDoubleArray(2);
    env->SetDoubleArrayRegion(result, 0, 2, out);
    return result;
}

/* String lastError() */
JNIEXPORT jstring JNICALL
Java_com_nimadev_nimmath_NativeEngine_nativeLastError(JNIEnv* env, jclass)
{
    return ToJString(env, NimMath_GetLastErrorMessage());
}

/* void clearError() */
JNIEXPORT void JNICALL
Java_com_nimadev_nimmath_NativeEngine_nativeClearError(JNIEnv*, jclass)
{
    NimMath_ClearLastError();
}

/* void setAngleMode(int) */
JNIEXPORT jint JNICALL
Java_com_nimadev_nimmath_NativeEngine_nativeSetAngleMode(JNIEnv*, jclass, jint mode)
{
    return NimMath_SetAngleMode(mode);
}

/* int getAngleMode() */
JNIEXPORT jint JNICALL
Java_com_nimadev_nimmath_NativeEngine_nativeGetAngleMode(JNIEnv*, jclass)
{
    return NimMath_GetAngleMode();
}

/* double constant(int id) */
JNIEXPORT jdouble JNICALL
Java_com_nimadev_nimmath_NativeEngine_nativeConstant(JNIEnv*, jclass, jint id)
{
    return NimMath_GetConstant(id);
}

} // extern "C"