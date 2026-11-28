@echo off
setlocal EnableExtensions
cd /d "%~dp0"

where msbuild.exe >nul 2>nul
if errorlevel 1 (
  echo MSBuild was not found. Run this from the Visual Studio 2022 Developer Command Prompt.
  exit /b 1
)

msbuild "BinikuMods.sln" /m /p:Configuration=Release /p:Platform=Win32
if errorlevel 1 exit /b %ERRORLEVEL%

echo.
echo Both ASI projects built successfully.
echo Keyboard: build\Win32\Release\BinikuKeyboard.asi
echo Caption:  build\Win32\Release\BinikuCaption.asi
endlocal
