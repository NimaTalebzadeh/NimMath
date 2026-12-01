@echo off
setlocal EnableDelayedExpansion

rem NimMath build script.
rem   Run from a "x64 Native Tools Command Prompt for VS 2026", or let the
rem   script locate vcvars64.bat itself.

set "PROJECT=%~dp0"
set "OUT=%PROJECT%build"
set "OBJ=%OUT%\obj"

rem cl.exe may already be on PATH (Developer Command Prompt). If not, locate
rem the Visual Studio installation and initialise its x64 environment.
where cl.exe >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo [ERROR] cl.exe not on PATH and vswhere.exe not found.
        echo         Run this from an x64 Native Tools Command Prompt for Visual Studio.
        exit /b 1
    )
    for /f "usebackq tokens=*" %%i in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
    if not defined VSPATH (
        echo [ERROR] No Visual Studio C++ toolset found.
        exit /b 1
    )
    call "!VSPATH!\VC\Auxiliary\Build\vcvars64.bat" >nul
    if errorlevel 1 (
        echo [ERROR] Failed to initialise the MSVC environment.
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
    "%PROJECT%src\Rounding.cpp" ^
    "%PROJECT%src\Constants.cpp" ^
    "%PROJECT%src\Exports.cpp"
if errorlevel 1 goto :fail

echo [2/3] Compiling the calculator ...
cl /nologo /std:c++20 /EHsc /W4 /O2 /permissive- /MT /DNOMINMAX /I"%PROJECT%include" ^
    /Fo"%OBJ%\\" /Fe"%OUT%\Calculator.exe" ^
    "%PROJECT%TestApp\main.cpp"
if errorlevel 1 goto :fail

echo [3/3] Compiling the test suite ...
cl /nologo /std:c++20 /EHsc /W4 /O2 /permissive- /MT /DNOMINMAX /I"%PROJECT%include" ^
    /Fo"%OBJ%\\" /Fe"%OUT%\NimMathTests.exe" ^
    "%PROJECT%Tests\tests.cpp"
if errorlevel 1 goto :fail

echo.
echo Build succeeded.
echo   %OUT%\NimMath.dll
echo   %OUT%\Calculator.exe
echo   %OUT%\NimMathTests.exe
echo.
echo Run:  "%OUT%\Calculator.exe"
echo Test: "%OUT%\NimMathTests.exe"
exit /b 0

:fail
echo.
echo [ERROR] Build failed.
exit /b 1