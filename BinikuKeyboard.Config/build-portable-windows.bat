@echo off
setlocal EnableExtensions
cd /d "%~dp0"

where java >nul 2>nul
if errorlevel 1 (
  echo A 64-bit JDK 21 is required. Install JDK 21 and add its bin folder to PATH.
  exit /b 1
)

for /f "tokens=3" %%V in ('java -XshowSettings:properties -version 2^>^&1 ^| findstr /c:"java.specification.version"') do set "JAVA_MAJOR=%%V"
if not "%JAVA_MAJOR%"=="21" (
  echo JDK 21 is required. Detected Java major version: %JAVA_MAJOR%
  exit /b 1
)
for /f "tokens=3" %%A in ('java -XshowSettings:properties -version 2^>^&1 ^| findstr /c:"os.arch"') do set "JAVA_ARCH=%%A"
if /i not "%JAVA_ARCH%"=="amd64" if /i not "%JAVA_ARCH%"=="x86_64" (
  echo A 64-bit x64 JDK is required. Detected architecture: %JAVA_ARCH%
  exit /b 1
)

echo Building the Kotlin Compose Desktop app image...
call gradlew.bat clean test createDistributable
set "RESULT=%ERRORLEVEL%"
if not "%RESULT%"=="0" (
  echo Build failed with exit code %RESULT%.
  exit /b %RESULT%
)

echo.
echo Build completed.
echo Portable application folder: build\compose\binaries\main\app
echo Copy the entire contents of that app folder to the game directory, or run the app and use Locate AI6WIN.exe.
