@echo off
setlocal enabledelayedexpansion

set TEMP=d:\AI\Trae\working\0425\build-v2\temp
set TMP=d:\AI\Trae\working\0425\build-v2\temp
mkdir %TEMP% 2>nul

set PATH=D:\QTfile\Tools\mingw730_64\bin;D:\QTfile\5.12.11\mingw73_64\bin;%PATH%

cd /d "d:\AI\Trae\working\0425\build-v2"

echo ============================================
echo   MelodyMind - Minimal Build v4 (Working)
echo ============================================

echo [1] Regenerating MOC files for simplified QmlBridge...
D:\QTfile\5.12.11\mingw73_64\bin\moc.exe ..\src\bridge\QmlBridge_simple.h -o moc\moc_QmlBridge_simple.cpp -I..\src -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtCore -ID:\QTfile\5.12.11\mingw73_64\include\QtGui -ID:\QTfile\5.12.11\mingw73_64\include\QtQml 2>&1
if errorlevel 1 (
    echo [ERROR] MOC generation failed!
    goto :error
)
echo [OK] MOC generated

echo.
echo [2] Regenerating QML resources (with new images)...
D:\QTfile\5.12.11\mingw73_64\bin\rcc.exe -name qml ..\qml.qrc -o rcc\qrc_qml.cpp 2>&1
echo [OK]

echo.
echo [3] Compiling source files...

set COMMON_FLAGS=-c -fno-keep-inline-dllexport -std=c++17 -O2 -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DQT_NO_DEBUG -DQT_QUICKCONTROLS2_LIB -DQT_QUICK_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_SQL_LIB -DQT_CORE_LIB
set INCLUDES=-I. -I..\src -I..\src\bridge -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtQuickControls2 -ID:\QTfile\5.12.11\mingw73_64\include\QtQuick -ID:\QTfile\5.12.11\mingw73_64\include\QtWidgets -ID:\QTfile\5.12.11\mingw73_64\include\QtGui -ID:\QTfile\5.12.11\mingw73_64\include\QtANGLE -ID:\QTfile\5.12.11\mingw73_64\include\QtQml -ID:\QTfile\5.12.11\mingw73_64\include\QtNetwork -ID:\QTfile\5.12.11\mingw73_64\include\QtSql -ID:\QTfile\5.12.11\mingw73_64\include\QtCore -Imoc -I/include -ID:\QTfile\5.12.11\mingw73_64\mkspecs\win32-g++

echo     Compiling main.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\main.cpp -o obj\main.o 2>&1
if errorlevel 1 (
    echo [ERROR] main.cpp failed!
    goto :error
)
echo     [OK] main.o

echo     Compiling QmlBridge_simple.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\bridge\QmlBridge_simple.cpp -o obj\QmlBridge_simple.o 2>&1
if errorlevel 1 (
    echo [ERROR] QmlBridge_simple.cpp failed!
    goto :error
)
echo     [OK] QmlBridge_simple.o

echo     Compiling moc_QmlBridge_simple.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% moc\moc_QmlBridge_simple.cpp -o obj\moc_QmlBridge_simple.o 2>&1
if errorlevel 1 (
    echo [ERROR] moc_QmlBridge_simple.cpp failed!
    goto :error
)
echo     [OK] moc_QmlBridge_simple.o

echo     Compiling qrc_qml.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% -DQT_CORE_LIB %INCLUDES% rcc\qrc_qml.cpp -o rcc\qrc_qml.o 2>&1
if errorlevel 1 (
    echo [ERROR] qrc_qml.cpp failed!
    goto :error
)
echo     [OK] qrc_qml.o

echo [OK] All source files compiled successfully

echo.
echo [4] Linking...
set LIBS=-lwinmm D:\QTfile\5.12.11\mingw73_64\lib\libQt5QuickControls2.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Quick.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Widgets.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Gui.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Qml.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Network.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Sql.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Core.a

D:\QTfile\Tools\mingw730_64\bin\g++.exe -mwindows "-Wl,-s" "-Wl,-subsystem,console" -mthreads -o bin\MelodyMind.exe obj\main.o obj\QmlBridge_simple.o obj\moc_QmlBridge_simple.o rcc\qrc_qml.o %LIBS% 2>&1
if errorlevel 1 (
    echo [ERROR] Linking failed!
    goto :error
)

if exist bin\MelodyMind.exe (
    for %%A in (bin\MelodyMind.exe) do set EXE_SIZE=%%~zA
    echo.
    echo ============================================
    echo   BUILD SUCCESSFUL!
    echo ============================================
    echo Output: bin\MelodyMind.exe (%EXE_SIZE% bytes)
) else (
    echo [ERROR] MelodyMind.exe not created!
    goto :error
)

echo.
echo ============================================
echo   Launching application...
echo ============================================
cd /d bin
MelodyMind.exe 2>&1

goto :end

:error
echo.
echo ============================================
echo   BUILD FAILED!
echo ============================================
pause
exit /b 1

:end
pause
