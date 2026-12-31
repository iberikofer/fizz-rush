@echo off
cd /d "%~dp0"
if not exist "build\build.ninja" (
    cmake -B build -G Ninja || exit /b %errorlevel%
)
cmake --build build || exit /b %errorlevel%
build\bin\fizz-rush.exe
