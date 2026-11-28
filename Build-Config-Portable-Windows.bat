@echo off
setlocal EnableExtensions
cd /d "%~dp0BinikuKeyboard.Config"
call build-portable-windows.bat
exit /b %ERRORLEVEL%
