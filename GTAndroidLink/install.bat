@echo off
setlocal
set "SRC=%~dp0"
set "DEST=%~1"

if "%DEST%"=="" (
  if exist "%LOCALAPPDATA%\VODKA\mods" set "DEST=%LOCALAPPDATA%\VODKA\mods"
  if exist "%LOCALAPPDATA%\vodka\mods" set "DEST=%LOCALAPPDATA%\vodka\mods"
)

if "%DEST%"=="" (
  echo Could not find a VODKA mods folder.
  echo Run: install.bat "C:\path\to\mods"
  pause
  exit /b 1
)

if not exist "%DEST%" mkdir "%DEST%"
if not exist "%DEST%" (
  echo Could not make "%DEST%".
  pause
  exit /b 1
)

if not exist "%DEST%\ViceHook.dll" (
  echo Warning: ViceHook.dll is not in "%DEST%".
  echo Install ViceHook 0.35.0 or newer there first, from
  echo https://github.com/0x000NULL/vicehook/releases
  echo.
)

copy /y "%SRC%GTAndroidLink.asi" "%DEST%\" >nul
if errorlevel 1 goto :err
copy /y "%SRC%GTAndroidLink.manifest.ini" "%DEST%\" >nul
if errorlevel 1 goto :err
if not exist "%DEST%\GTAndroidLink.ini" copy /y "%SRC%GTAndroidLink.ini" "%DEST%\" >nul
if errorlevel 1 goto :err

echo.
echo Installed GTAndroid Link to "%DEST%"
echo Start the game, open the phone and choose GTAndroid Link.
pause
exit /b 0

:err
echo.
echo Could not copy the files. Close the game and run this again.
pause
exit /b 1
