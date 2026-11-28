@echo off
setlocal EnableExtensions
set "GRADLE_VERSION=9.7.1"
set "GRADLE_SHA256=acd53f1edaf02f1a8ff99879f8a34b302661a057d9b063ae9e35b552f804d20a"
set "ROOT=%LOCALAPPDATA%\BinikuKeyboardBuildCache"
set "GRADLE_HOME=%ROOT%\gradle-%GRADLE_VERSION%"
set "GRADLE_EXE=%GRADLE_HOME%\bin\gradle.bat"

if exist "%GRADLE_EXE%" goto run_gradle
if not exist "%ROOT%" mkdir "%ROOT%"
set "ZIP=%ROOT%\gradle-%GRADLE_VERSION%-bin.zip"

echo Gradle %GRADLE_VERSION% is not installed in the BinikuKeyboard build cache.
echo Downloading the official Gradle distribution...
powershell -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; $ProgressPreference='SilentlyContinue'; Invoke-WebRequest -Uri 'https://services.gradle.org/distributions/gradle-%GRADLE_VERSION%-bin.zip' -OutFile '%ZIP%'"
if errorlevel 1 (
  echo Failed to download Gradle. Check your internet connection and try again.
  exit /b 1
)

powershell -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; $actual=(Get-FileHash -Algorithm SHA256 '%ZIP%').Hash.ToLower(); if ($actual -ne '%GRADLE_SHA256%') { throw 'Gradle distribution checksum mismatch' }; Expand-Archive -LiteralPath '%ZIP%' -DestinationPath '%ROOT%' -Force"
if errorlevel 1 (
  echo Gradle archive verification or extraction failed. The downloaded archive was not trusted.
  exit /b 1
)

if not exist "%GRADLE_EXE%" (
  echo Gradle extraction did not produce the expected executable: %GRADLE_EXE%
  exit /b 1
)

:run_gradle
call "%GRADLE_EXE%" %*
exit /b %ERRORLEVEL%
