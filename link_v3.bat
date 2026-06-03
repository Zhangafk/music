@echo off
cd /d "d:\AI\Trae\working\0425\build-v2"

set PATH=D:\QTfile\Tools\mingw730_64\bin;D:\QTfile\5.12.11\mingw73_64\bin;%PATH%

echo Linking MelodyMind.exe (Full Version v3.0)...

D:\QTfile\Tools\mingw730_64\bin\g++.exe -mwindows -Wl,-s -Wl,-subsystem,console -mthreads -o bin\MelodyMind.exe obj\main.o obj\QmlBridge_Full.o obj\moc_QmlBridge_Full.o rcc\qrc_qml.o -lwinmm D:\QTfile\5.12.11\mingw73_64\lib\libQt5QuickControls2.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Quick.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Widgets.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Gui.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Qml.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Network.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Sql.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Core.a

if exist bin\MelodyMind.exe (
    for %%A in (bin\MelodyMind.exe) do echo [SUCCESS] Size: %%~zA bytes
    echo.
    echo Launching...
    cd /d bin
    start MelodyMind.exe
) else (
    echo [ERROR] Build failed!
    pause
)
