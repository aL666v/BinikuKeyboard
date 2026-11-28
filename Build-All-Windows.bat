@echo off
setlocal EnableExtensions
cd /d "%~dp0"

call Build-ASIs-Release-Win32.bat
if errorlevel 1 exit /b %ERRORLEVEL%

call Build-Config-Portable-Windows.bat
if errorlevel 1 exit /b %ERRORLEVEL%

echo.
echo All source components built successfully.
endlocal
