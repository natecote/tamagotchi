@echo off
cd /d "%~dp0"
if not exist .flash-env\Scripts\python.exe py -3 -m venv .flash-env
if errorlevel 1 goto failure
.flash-env\Scripts\python.exe -c "import esptool, serial" >nul 2>&1
if errorlevel 1 .flash-env\Scripts\python.exe -m pip install esptool==4.9.0
if errorlevel 1 goto failure
.flash-env\Scripts\python.exe tools\flash.py
pause
exit /b
:failure
echo Install Python 3 from python.org, then try again.
pause
