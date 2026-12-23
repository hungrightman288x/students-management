@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>&1 || goto missing
where g++ >nul 2>&1 || goto missing
if exist build\CMakeCache.txt (
    cmake -S . -B build
    goto compile
)
where ninja >nul 2>&1
if errorlevel 1 (
    where mingw32-make >nul 2>&1 || goto missing
    cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
) else (
    cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
)
:compile
if errorlevel 1 goto failed
cmake --build build --parallel 4 || goto failed
pushd build
ctest --output-on-failure
if errorlevel 1 (
    popd
    goto failed
)
popd
start "" "build\student_management.exe"
exit /b 0
:missing
echo Add CMake, MinGW g++ and Ninja or mingw32-make to PATH.
pause
exit /b 1
:failed
echo Build or tests failed. Close Student Management and check the output above.
pause
exit /b 1
