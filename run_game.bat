@echo off
cd /d "%~dp0"
if not exist "game.exe" (
    echo Compiling Rush Hour...
    mingw32-make
    if errorlevel 1 (
        echo Build failed!
        pause
        exit /b 1
    )
)
start "" "game.exe"
