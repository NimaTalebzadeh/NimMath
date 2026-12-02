package com.nimadev.nimmath

/**
 * Kotlin façade over the NimMath native engine.
 *
 * The engine is compiled into libnimmath.so and reached through JNI. Every
 * mathematical operation runs in native C++20; this class only marshals values.
 */
object NativeEngine {

    init {
        System.loadLibrary("nimmath")
    }

    /** Result of an evaluation: a value, or an error message when [ok] is false. */
    data class Result(val value: Double, val error: String?) {
        val ok: Boolean get() = error == null
    }

    enum class AngleMode(val id: Int) {
        RADIANS(0), DEGREES(1), GRADIANS(2);
    }

    /**
     * Evaluates an infix expression such as "sin(cos(5))+2^3" in the current
     * angle mode. Unclosed parentheses are closed automatically.
     */
    fun evaluate(expression: String): Result {
        val out = nativeEvaluate(expression)
        val code = out[1].toInt()
        return if (code == 0) {
            Result(out[0], null)
        } else {
            Result(Double.NaN, nativeLastError())
        }
    }

    fun setAngleMode(mode: AngleMode) {
        nativeSetAngleMode(mode.id)
    }

    fun angleMode(): AngleMode =
        AngleMode.entries.firstOrNull { it.id == nativeGetAngleMode() } ?: AngleMode.RADIANS

    /** Reads one of the engine constants (ids match NimConstant in NimMathTypes.h). */
    fun constant(id: Int): Double = nativeConstant(id)

    fun clearError() = nativeClearError()

    // ---- JNI entry points (see nimbridge.cpp) ----
    private external fun nativeEvaluate(expr: String): DoubleArray
    private external fun nativeLastError(): String
    private external fun nativeClearError()
    private external fun nativeSetAngleMode(mode: Int): Int
    private external fun nativeGetAngleMode(): Int
    private external fun nativeConstant(id: Int): Double
}