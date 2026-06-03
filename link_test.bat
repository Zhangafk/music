@echo off
cd /d "d:\AI\Trae\working\0425\build-v2"

echo ============================================
echo   Linking MelodyMind.exe (Manual)
echo ============================================

set PATH=D:\QTfile\Tools\mingw730_64\bin;D:\QTfile\5.12.11\mingw73_64\bin;%PATH%

echo Running linker...
D:\QTfile\Tools\mingw730_64\bin\g++.exe -mwindows -Wl,-s -Wl,-subsystem,console -mthreads -o bin\MelodyMind.exe obj\main.o obj\QmlBridge_simple.o obj\moc_QmlBridge_simple.o rcc\qrc_qml.o -lwinmm D:\QTfile\5.12.11\mingw73_64\lib\libQt5QuickControls2.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Quick.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Widgets.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Gui.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Qml.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Network.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Sql.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Core.a

if %ERRORLEVEL% EQU 0 (
    echo.
    echo [SUCCESS] Link completed!
    if exist bin\MelodyMind.exe (
        for %%A in (bin\MelodyMind.exe) do echo File size: %%~zA bytes
        echo.
        echo Launching application...
        cd /d bin
        start MelodyMind.exe
    )
) else (
    echo.
    echo [ERROR] Link failed with error code: %ERRORLEVEL%
)

pause
