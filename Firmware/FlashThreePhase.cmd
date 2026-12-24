@echo off
setlocal
echo ==========================================================
echo MPSU  -  ESP32 DevKit V1  -  Three-phase SPWM
echo ==========================================================
echo [1/4] Checking tools and preparing sources...
set "MODE=%~1"
set "STAGE=project folder"
cd /d "%~dp0" || goto failed
set "CLI=C:\ProgramData\MATLAB\SupportPackages\R2025b\aCLI"
set "ESP=%CLI%\data\packages\esp32\tools\esptool_py\4.5.1\esptool.exe"
set "BUILD=%TEMP%\mpsu_three_build"
if /I "%MODE%"=="--build-only" if not "%~2"=="" set "BUILD=%~2"
set "SRC=%TEMP%\mpsu_three_src_%RANDOM%_%RANDOM%\EspThreePhase"
set "STAGE=missing compiler, configuration or source file"
for %%F in ("%CLI%\arduino-cli.exe" "%CLI%\arduino-cli.yaml" "EspController\src\generated\ain_controller.c" "EspController\src\generated\ain_controller.h" "..\MATLAB\ain_xcp_2ms.partitions.bin") do (
  if not exist "%%~F" (
    echo Missing: %%~F
    goto failed
  )
)
set "STAGE=copying sources"
mkdir "%SRC%\src\generated" || goto failed
copy /Y "EspThreePhase\EspThreePhase.ino" "%SRC%\" >nul || goto failed
copy /Y "EspThreePhase\page.h" "%SRC%\" >nul || goto failed
for %%F in (c h) do copy /Y "EspController\src\generated\*.%%F" "%SRC%\src\generated\" >nul || goto failed
echo [2/4] Compiling ESP32 firmware. Please wait...
echo Arduino CLI may be silent for a minute. No need to press BOOT yet.
echo Started at %TIME%
set "STAGE=Arduino CLI compilation"
"%CLI%\arduino-cli.exe" compile --fqbn esp32:esp32:esp32doit-devkit-v1 --build-path "%BUILD%" --config-file "%CLI%\arduino-cli.yaml" "%SRC%"
if errorlevel 1 goto failed
echo [3/4] Checking flash partition layout...
set "STAGE=partition layout check"
fc /b "%BUILD%\EspThreePhase.ino.partitions.bin" "..\MATLAB\ain_xcp_2ms.partitions.bin" >nul
if errorlevel 1 goto failed
echo Build OK at %TIME%
if /I "%MODE%"=="--build-only" (
  echo Build only. No connection to COM4.
  exit /b 0
)
echo [4/4] Ready to flash ESP32 on COM4. USB ONLY.
echo Disconnect power electronics. GPIO25, GPIO26 and GPIO27 must be free.
echo Close serial monitors and Simulink external mode.
set "STAGE=flash confirmation"
if not exist "%ESP%" goto failed
choice /C YN /M "Replace application on COM4"
if errorlevel 3 goto failed
if errorlevel 2 exit /b 0
if not errorlevel 1 exit /b 1
echo Hold BOOT, tap EN, release BOOT. Then press any key.
pause
set "STAGE=upload to COM4"
"%ESP%" --chip esp32 --port COM4 --baud 115200 --before no_reset --after hard_reset --connect-attempts 3 write_flash 0x10000 "%BUILD%\EspThreePhase.ino.bin"
if errorlevel 1 goto failed
echo Done. Connect to MPSU-Scope and visit http://192.168.4.1/
pause
exit /b 0
:failed
echo ERROR during %STAGE%. See details above.
if /I not "%MODE%"=="--build-only" pause
exit /b 1
