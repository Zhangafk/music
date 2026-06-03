@echo off
title MelodyMind

set QT_DIR=D:\QTfile\5.12.11\mingw73_64\bin
set MINGW_DIR=D:\QTfile\Tools\mingw730_64\bin
set EXE_PATH=%~dp0release\MelodyMind.exe

echo ========================================
echo   MelodyMind - AI Music Player
echo ========================================
echo.

if not exist "%EXE_PATH%" (
    echo [ERROR] MelodyMind.exe not found
    echo Please build the project first
    pause
    exit /b 1
)

if not exist "%QT_DIR%\Qt5Widgets.dll" (
    echo [ERROR] Qt library not found
    echo Path: %QT_DIR%
    pause
    exit /b 1
)

set PATH=%QT_DIR%;%MINGW_DIR%;%PATH%

echo [OK] Starting application...
cd /d "%~dp0release"
start "" "MelodyMind.exe"

echo.
echo If you don't see the window, check the taskbar
pause
