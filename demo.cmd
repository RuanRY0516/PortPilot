@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "TEST=tools\portpilot_loopback.exe"
if not exist "%TEST%" set "TEST=build\Release\portpilot_loopback.exe"
if not exist "%TEST%" set "TEST=build\Debug\portpilot_loopback.exe"
if not exist "%TEST%" (
    echo Build the project with BUILD_TESTING=ON first.
    popd
    pause
    exit /b 1
)
echo Watch the history tab in PortPilotDesktop during this 10 second test.
"%TEST%" --demo
set "RESULT=%ERRORLEVEL%"
if not "%RESULT%"=="0" echo Test failed. Check messages above.
popd
pause
exit /b %RESULT%
