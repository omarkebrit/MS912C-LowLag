@echo off
setlocal
pushd "%~dp0usbdisplay" || exit /b 1
call scripts\test.bat
if errorlevel 1 goto fail
call scripts\build-driver.bat Release x64
if errorlevel 1 goto fail
if not exist "build\driver\x64\Release\usbdisplaydd.dll" goto fail
echo.
echo Build finished. No driver installed. The DLL is not a standalone installer.
echo Output: %CD%\build\driver\x64\Release\usbdisplaydd.dll
popd
pause
exit /b 0
:fail
echo.
echo Build or tests failed. Check the Visual Studio C++ workload, SDK and WDK.
popd
pause
exit /b 1
