@echo off
cd /d "%~dp0"
if not exist "bin\hospital_engine.exe" (
    call build.bat
)
python gui_server.py
