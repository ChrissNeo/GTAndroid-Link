@echo off
setlocal
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 (
  echo cmake was not found. Install CMake, or use the prebuilt GTAndroidLink.asi.
  pause
  exit /b 1
)

cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 (
  pause
  exit /b 1
)
cmake --build build --config Release
if errorlevel 1 (
  pause
  exit /b 1
)

echo.
echo Built build\Release\GTAndroidLink.asi
echo Copy it, GTAndroidLink.manifest.ini and GTAndroidLink.ini into your mods folder.
pause
