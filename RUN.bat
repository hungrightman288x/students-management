@echo off
setlocal
cd /d "%~dp0"
if not exist "data\students.txt" (
    echo Missing data folder. Extract the entire ZIP first.
    pause
    exit /b 1
)
if not exist "build\student_management.exe" (
    call BUILD_AND_RUN.bat
    exit /b
)
start "" "build\student_management.exe"
