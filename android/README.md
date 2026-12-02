# NimMath for Android

The same C++20 engine, compiled to `libnimmath.so` (arm64-v8a and x86_64) and
driven by a Jetpack Compose calculator. Package: `com.nimadev.nimmath`.

The engine sources under `../src/` and `../include/` are shared verbatim with the
Windows build; only the JNI bridge (`app/src/main/cpp/nimbridge.cpp`) and the
Kotlin UI are Android-specific. `NimMathTypes.h` makes `NIM_API`/`NIM_CALL`
expand to `__declspec(...)`/`__cdecl` on Windows and to default-visibility on
Android, so the same files compile on both.

## Layout

```
android/
  app/src/main/cpp/
    CMakeLists.txt          builds libnimmath.so from ../src + nimbridge.cpp
    nimbridge.cpp           JNI entry points -> NimMath C ABI
  app/src/main/java/com/nimadev/nimmath/
    NativeEngine.kt         Kotlin façade (evaluate, angle mode, constants)
    MainActivity.kt         Compose UI, three modes, button-driven
  app/src/main/res/         strings, theme, launcher icons
  app/build.gradle.kts      AGP 9, built-in Kotlin, Compose, signing config
```

## Build

Requirements: Android SDK (platform 36), NDK 26.3, CMake 3.22.1, JDK 17+.

Put your SDK path in `local.properties`:

```
sdk.dir=C:/Users/<you>/AppData/Local/Android/Sdk
```

Then:

```powershell
cd android
.\gradlew assembleDebug      # debug APK
.\gradlew assembleRelease    # signed release (needs keystore.properties)
```

Output: `app/build/outputs/apk/{debug,release}/`.

## Signing

Signing credentials are read from `keystore.properties` at the project root,
which is **gitignored** and must never be committed:

```
storeFile=C:/path/to/upload-keystore.jks
storePassword=...
keyAlias=...
keyPassword=...
```

If the file is absent, `assembleRelease` produces an unsigned APK.

## How the UI reaches the engine

```
Compose button -> NativeEngine.evaluate("sin(cos(5))")
              -> JNI nativeEvaluate  (nimbridge.cpp)
              -> NimMath_Evaluate     (src/Expression.cpp, shared)
              -> result double[] {value, errorCode}
```

Functions insert `name(`, so pressing **sin → cos → 5 → =** builds and evaluates
`sin(cos(5))`. Three modes — Simple, Advanced, and Full (ten grouped pages of
every function and constant) — mirror the Windows app.

## Verified

- `assembleDebug` and `assembleRelease` both succeed.
- `libnimmath.so` exports 137 symbols including `NimMath_Evaluate`, `Sin`,
  `Gamma`, `Beta`, `NormCDF`, plus the six JNI entry points.
- Release APK signature verified: `CN=Nima Talebzadeh, OU=NimaDev`.

The engine math itself is covered by the Windows test suite (118 checks, run
against the identical sources). The Compose UI requires a device or emulator to
run; this checkout was built without one, so the UI has not been launched here.