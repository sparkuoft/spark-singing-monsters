@echo off
setlocal
cd /d "%~dp0"
where g++ >nul 2>nul
if not errorlevel 1 goto compile
if exist "C:\msys64\ucrt64\bin\g++.exe" (
    set "PATH=C:\msys64\ucrt64\bin;%PATH%"
    goto compile
)
echo No native g++ compiler found. See README.md: compiler setup.
exit /b 69
:compile
if not exist build mkdir build
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -Isim src\Support.cpp src\TimelineFunctions.cpp src\PlaybackFunctions.cpp tests\TestMain.cpp -o build\spark_tests.exe
if errorlevel 1 exit /b 1
build\spark_tests.exe %*
exit /b %errorlevel%
