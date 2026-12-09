@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "ROOT=%~dp0"

set "TARGET_LOCAL=%LOCALAPPDATA%"
if defined HCSUDA_TEST_LOCAL set "TARGET_LOCAL=%HCSUDA_TEST_LOCAL%"
set "TARGET_ROAMING=%APPDATA%"
if defined HCSUDA_TEST_ROAMING set "TARGET_ROAMING=%HCSUDA_TEST_ROAMING%"
set "TARGET_DESKTOP=%USERPROFILE%\Desktop"
if defined HCSUDA_TEST_DESKTOP set "TARGET_DESKTOP=%HCSUDA_TEST_DESKTOP%"

where cmake >nul 2>&1
if errorlevel 1 (
  echo [FEHLER] cmake wurde nicht gefunden.
  exit /b 1
)
where python >nul 2>&1
if errorlevel 1 (
  echo [FEHLER] python wurde nicht gefunden.
  exit /b 1
)

set "SETUP=%ROOT%artifacts\HCSUDA-v10.0.0-Setup-x64-Vulkan.exe"
if not exist "%SETUP%" set "SETUP=%ROOT%build\windows-release\Release\HCSUDA-Setup-x64.exe"
if not exist "%SETUP%" (
  echo [1/5] Baue den Release-Installer aus den Quellen.
  cmake --preset windows-release
  if errorlevel 1 exit /b 1
  cmake --build build\windows-release --config Release --parallel 4
  if errorlevel 1 exit /b 1
)
if not exist "%SETUP%" (
  echo [FEHLER] Kein Installer gefunden: %SETUP%
  exit /b 1
)

echo [2/5] Installiere HCSUDA lokal nach %TARGET_LOCAL%\Programs\HCSUDA
set "LOCALAPPDATA=%TARGET_LOCAL%"
set "APPDATA=%TARGET_ROAMING%"
set "HCSUDA_DESKTOP_DIR=%TARGET_DESKTOP%"
"%SETUP%"
if errorlevel 1 (
  echo [FEHLER] Die Installation ist fehlgeschlagen.
  exit /b 1
)

echo [3/5] Lege die aktuelle SHWTY-Mobile APK auf den Desktop.
set "APK=%ROOT%artifacts\SHWTY-Mobile-v10.2.0-rc.3.apk"
if not exist "%APK%" (
  powershell -NoProfile -ExecutionPolicy Bypass -File "%ROOT%scripts\build_android_apk.ps1"
  if errorlevel 1 exit /b 1
)
if not exist "%APK%" (
  echo [FEHLER] Die APK wurde nicht erstellt.
  exit /b 1
)
copy /Y "%APK%" "%TARGET_DESKTOP%\SHWTY-Mobile-v10.2.0-rc.3.apk" >nul
if errorlevel 1 (
  echo [FEHLER] Die APK konnte nicht auf den Desktop kopiert werden.
  exit /b 1
)

echo [4/5] Pruefe die Desktop-Shortcuts.
set "STUDIO_LNK=%TARGET_DESKTOP%\HCSUDA Studio.lnk"
if not exist "%STUDIO_LNK%" (
  echo [FEHLER] Desktop-Shortcut fehlt: %STUDIO_LNK%
  exit /b 1
)
for %%S in ("HCSUDA Phone Connect.lnk" "HCSUDA Doctor.lnk" "HCSUDA Coder.lnk") do (
  if not exist "%TARGET_DESKTOP%\%%~S" echo [WARNUNG] Shortcut fehlt: %%~S
)

echo [5/5] Oeffne HCSUDA Studio.
if not defined HCSUDA_NO_OPEN start "" "%STUDIO_LNK%"

echo HCSUDA_LOCAL_INSTALL_PASS desktop=%TARGET_DESKTOP% install=%TARGET_LOCAL%\Programs\HCSUDA apk=%TARGET_DESKTOP%\SHWTY-Mobile-v10.2.0-rc.3.apk
endlocal
exit /b 0
