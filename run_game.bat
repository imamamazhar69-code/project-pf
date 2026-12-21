@echo off
cd /d "%~dp0"
if not exist "rush_hour.exe" (
    echo Compiling Rush Hour...
    g++ -Wall -Wextra -std=c++11 -O2 260201047_project.cpp -o rush_hour.exe -lfreeglut -lopengl32 -lglu32
    if errorlevel 1 (
        echo Build failed!
        pause
        exit /b 1
    )
)
start "" "rush_hour.exe"
