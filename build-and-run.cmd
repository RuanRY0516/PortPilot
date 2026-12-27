@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1

rem Prefer the user's Visual Studio 2026 Community installation.
set "TOOLS=%ProgramFiles%\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin"
if exist "%TOOLS%\cmake.exe" goto configure
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto fallback
for /f "delims=" %%I in ('"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath') do set "TOOLS=%%I\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin"
if exist "%TOOLS%\cmake.exe" goto configure

:fallback
set "TOOLS="
for %%I in (cmake.exe) do set "TOOLS=%%~dp$PATH:I"
if not defined TOOLS goto missing

:configure
if not exist "%TOOLS%\ctest.exe" goto missing
echo [1/3] Configuring PortPilot...
"%TOOLS%\cmake.exe" -S . -B build -G "Visual Studio 18 2026" -A x64 -DBUILD_TESTING=ON
if errorlevel 1 goto failed

echo [2/3] Building...
"%TOOLS%\cmake.exe" --build build --config Debug --parallel
if errorlevel 1 goto failed

echo [3/3] Running tests...
"%TOOLS%\ctest.exe" --test-dir build -C Debug --output-on-failure
if errorlevel 1 goto failed

".\build\Debug\PortPilot.exe"
if errorlevel 1 goto failed
popd
exit /b 0

:missing
echo Could not find CMake and CTest. Check Visual Studio 2026 C++ CMake tools.
goto stop

:failed
echo PortPilot stopped. See the first error above.
echo For LNK1168, exit any running copy from this folder by choosing 0.
:stop
popd
pause
exit /b 1
