@echo off
setlocal
cd /d "%~dp0"
set "CLI=C:\ProgramData\MATLAB\SupportPackages\R2025b\aCLI"
set "ESP=%CLI%\data\packages\esp32\tools\esptool_py\4.5.1\esptool.exe"
set "BUILD=%TEMP%\mpsu_controller_build"
echo MPSU ESP32 DevKit V1 / COM4 / USB ONLY
echo Disconnect power electronics. Close Simulink external mode and serial monitors.
echo This replaces the current application on COM4.
choice /C YN /M "Build and flash EspController"
if errorlevel 2 exit /b 1
"%CLI%\arduino-cli.exe" compile --fqbn esp32:esp32:esp32doit-devkit-v1 --build-path "%BUILD%" --config-file "%CLI%\arduino-cli.yaml" EspController
if errorlevel 1 goto failed
fc /b "%BUILD%\EspController.ino.partitions.bin" "..\MATLAB\ain_xcp_2ms.partitions.bin" >nul
if errorlevel 1 goto failed
echo Hold BOOT, tap EN, release BOOT. Then press any key.
pause
"%ESP%" --chip esp32 --port COM4 --baud 115200 --before no_reset --after hard_reset --connect-attempts 3 write_flash 0x10000 "%BUILD%\EspController.ino.bin"
if errorlevel 1 goto failed
echo Done. Connect to MPSU-Scope and visit http://192.168.4.1/
pause
exit /b 0
:failed
echo Failed. Check COM4, boot mode and build messages.
pause
exit /b 1
