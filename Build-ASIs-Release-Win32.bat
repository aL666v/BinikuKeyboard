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

set "STAGE_DIR=%~dp0build\GameInstall\scripts"
if not exist "%STAGE_DIR%" mkdir "%STAGE_DIR%"
copy /Y "%~dp0build\Win32\Release\BinikuKeyboard.asi" "%STAGE_DIR%\BinikuKeyboard.asi" >nul
if errorlevel 1 exit /b %ERRORLEVEL%
copy /Y "%~dp0build\Win32\Release\BinikuCaption.asi" "%STAGE_DIR%\BinikuCaption.asi" >nul
if errorlevel 1 exit /b %ERRORLEVEL%

echo.
echo Both ASI projects built successfully.
echo Build outputs:
echo   build\Win32\Release\BinikuKeyboard.asi
echo   build\Win32\Release\BinikuCaption.asi
echo Staged plugin folder:
echo   build\GameInstall\scripts\
endlocal
