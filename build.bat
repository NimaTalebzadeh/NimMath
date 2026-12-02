@echo off
setlocal EnableDelayedExpansion

rem NimMath build script.
rem   Run from a "x64 Native Tools Command Prompt for VS 2026", or let the
rem   script locate vcvars64.bat itself.

set "PROJECT=%~dp0"
set "OUT=%PROJECT%build"
set "OBJ=%OUT%\obj"

rem cl.exe may already be on PATH (Developer Command Prompt). If not, initialise
rem the x64 MSVC environment for the newest Visual Studio installation found.
where cl.exe >nul 2>&1
if errorlevel 1 (
    rem Already inside a VS environment: just use its vcvars.
    if defined VCINSTALLDIR (
        call "%VCINSTALLDIR%Auxiliary\Build\vcvars64.bat" >nul
    ) else (
        set "VCVARS="
        for %%Y in (18 17 2022) do (
            if not defined VCVARS (
                for %%E in (Enterprise Professional Community BuildTools) do (
                    if not defined VCVARS (
                        if exist "%ProgramFiles%\Microsoft Visual Studio\%%Y\%%E\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\%%Y\%%E\VC\Auxiliary\Build\vcvars64.bat"
                        if not defined VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\%%Y\%%E\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\%%Y\%%E\VC\Auxiliary\Build\vcvars64.bat"
                    )
                )
            )
        )
        if not defined VCVARS (
            echo [ERROR] No Visual Studio C++ toolset found.
            echo         Run this from an x64 Native Tools Command Prompt for Visual Studio.
            exit /b 1
        )
        call "!VCVARS!" >nul
    )
    if errorlevel 1 (
        echo [ERROR] Failed to initialise the MSVC environment.
        exit /b 1
    )
    where cl.exe >nul 2>&1
    if errorlevel 1 (
        echo [ERROR] cl.exe still not available after initialising the toolset.
        exit /b 1
    )
)

echo ============================================
echo  NimMath build
echo ============================================

if not exist "%OUT%" mkdir "%OUT%"
if not exist "%OBJ%" mkdir "%OBJ%"

rem /MT links the C runtime statically, so the DLL and the executables have no
rem vcruntime140 / msvcp140 dependency: they run on any Windows x64 system.
set "CXXFLAGS=/nologo /std:c++20 /EHsc /W4 /O2 /permissive- /MT /DNOMINMAX /DNIM_MATH_EXPORTS /I"%PROJECT%include""

echo [1/3] Compiling NimMath.dll ...
cl %CXXFLAGS% /LD /Fo"%OBJ%\\" /Fe"%OUT%\NimMath.dll" ^
    "%PROJECT%src\Arithmetic.cpp" ^
    "%PROJECT%src\Powers.cpp" ^
    "%PROJECT%src\Trigonometry.cpp" ^
    "%PROJECT%src\Hyperbolic.cpp" ^
    "%PROJECT%src\Logarithms.cpp" ^
    "%PROJECT%src\Combinatorics.cpp" ^
    "%PROJECT%src\NumberTheory.cpp" ^
    "%PROJECT%src\Statistics.cpp" ^
    "%PROJECT%src\SpecialFunctions.cpp" ^
    "%PROJECT%src\SpecialExtended.cpp" ^
    "%PROJECT%src\Rounding.cpp" ^
    "%PROJECT%src\Constants.cpp" ^
    "%PROJECT%src\Expression.cpp" ^
    "%PROJECT%src\Exports.cpp"
if errorlevel 1 goto :fail

echo [2/3] Compiling the calculator ...
cl /nologo /std:c++20 /EHsc /W4 /O2 /permissive- /MT /DNOMINMAX /I"%PROJECT%include" ^
    /Fo"%OBJ%\\" /Fe"%OUT%\Calculator.exe" ^
    "%PROJECT%TestApp\main.cpp"
if errorlevel 1 goto :fail

echo [3/4] Compiling the test suite ...
cl /nologo /std:c++20 /EHsc /W4 /O2 /permissive- /MT /DNOMINMAX /I"%PROJECT%include" ^
    /Fo"%OBJ%\\" /Fe"%OUT%\NimMathTests.exe" ^
    "%PROJECT%Tests\tests.cpp"
if errorlevel 1 goto :fail

echo [4/5] Compiling the C++ client example ...
cl /nologo /std:c++20 /EHsc /W4 /O2 /permissive- /MT /DNOMINMAX /I"%PROJECT%include" ^
    /Fo"%OBJ%\\" /Fe"%OUT%\CppClient.exe" ^
    "%PROJECT%Examples\CppClient.cpp"
if errorlevel 1 goto :fail

echo [5/5] Compiling the GUI calculator ...
rc /nologo /fo "%OBJ%\\app.res" "%PROJECT%Gui\res\app.rc"
if errorlevel 1 goto :fail
cl /nologo /std:c++20 /EHsc /W4 /O2 /permissive- /MT /utf-8 /DNOMINMAX /I"%PROJECT%include" ^
    /Fo"%OBJ%\\" /Fe"%OUT%\NimMathGui.exe" ^
    "%PROJECT%Gui\GuiApp.cpp" ^
    "%OBJ%\\app.res" ^
    /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib
if errorlevel 1 goto :fail

echo.
echo Build succeeded.
echo   %OUT%\NimMath.dll
echo   %OUT%\Calculator.exe
echo   %OUT%\NimMathTests.exe
echo   %OUT%\CppClient.exe
echo   %OUT%\NimMathGui.exe
echo.
echo Run:   "%OUT%\Calculator.exe"  (console)
echo GUI:   "%OUT%\NimMathGui.exe"
echo Test:  "%OUT%\NimMathTests.exe"
echo Client: "%OUT%\CppClient.exe"
exit /b 0

:fail
echo.
echo [ERROR] Build failed.
exit /b 1