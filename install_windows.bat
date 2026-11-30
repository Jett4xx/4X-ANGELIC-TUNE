@echo off
setlocal
cd /d "%~dp0"
net session >nul 2>nul
if errorlevel 1 (
  echo [!] Please right-click this file and choose "Run as administrator".
  pause & exit /b 1
)
if not exist "VST3\4X ANGELIC TUNE.vst3" (
  echo [!] Build the plugin first: run build_windows.bat
  pause & exit /b 1
)
xcopy /E /I /Y "VST3\4X ANGELIC TUNE.vst3" "C:\Program Files\Common Files\VST3\4X ANGELIC TUNE.vst3\" >nul
echo Installed to C:\Program Files\Common Files\VST3
echo Now open FL Studio: Options ^> Manage plugins ^> Find installed plugins ^(Start scan^).
pause
