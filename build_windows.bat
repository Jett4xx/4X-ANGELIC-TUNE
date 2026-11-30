@echo off
setlocal
cd /d "%~dp0"
echo ==============================================
echo   4X ANGELIC TUNE - Windows build
echo ==============================================

where cmake >nul 2>nul
if errorlevel 1 (
  echo [!] CMake not found. Install it from https://cmake.org/download  ^(tick "Add to PATH"^)
  pause & exit /b 1
)
where git >nul 2>nul
if errorlevel 1 (
  echo [!] Git not found. Install it from https://git-scm.com/download/win
  pause & exit /b 1
)

echo.
echo [1/3] Configuring ^(downloads JUCE the first time, needs internet^)...
cmake -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 (
  echo [!] Configure failed. Make sure Visual Studio 2022 or "Build Tools for Visual Studio 2022"
  echo     is installed with the "Desktop development with C++" workload.
  pause & exit /b 1
)

echo.
echo [2/3] Building ^(a few minutes^)...
cmake --build build --config Release
if errorlevel 1 (
  echo [!] Build failed. Copy the error text and send it back to Claude to get it fixed.
  pause & exit /b 1
)

echo.
echo [3/3] Collecting the plugin into the VST3 folder...
if exist "VST3" rmdir /s /q "VST3"
mkdir "VST3"
xcopy /E /I /Y "build\AngelicTune_artefacts\Release\VST3\4X ANGELIC TUNE.vst3" "VST3\4X ANGELIC TUNE.vst3\" >nul

echo.
echo DONE.  Your plugin is in:  %~dp0VST3\4X ANGELIC TUNE.vst3
echo Next: right-click install_windows.bat ^> Run as administrator, then rescan plugins in FL Studio.
pause
