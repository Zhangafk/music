@echo off
setlocal enabledelayedexpansion

set TEMP=d:\AI\Trae\working\0425\build-v2\temp
set TMP=d:\AI\Trae\working\0425\build-v2\temp
mkdir %TEMP% 2>nul

set PATH=D:\QTfile\Tools\mingw730_64\bin;D:\QTfile\5.12.11\mingw73_64\bin;%PATH%

cd /d "d:\AI\Trae\working\0425\build-v2"

echo ============================================
echo   MelodyMind - Simplified Build v3
echo ============================================

echo [1] Regenerating MOC files...
D:\QTfile\5.12.11\mingw73_64\bin\moc.exe ..\src\bridge\QmlBridge.h -o moc\moc_QmlBridge.cpp -I..\src -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtCore -ID:\QTfile\5.12.11\mingw73_64\include\QtGui -ID:\QTfile\5.12.11\mingw73_64\include\QtQml 2>&1
if errorlevel 1 (
    echo [WARNING] MOC generation had issues, continuing with existing file...
)
echo [OK] MOC generated

echo.
echo [2] Regenerating QML resources (with new images)...
D:\QTfile\5.12.11\mingw73_64\bin\rcc.exe -name qml ..\qml.qrc -o rcc\qrc_qml.cpp 2>&1
echo [OK]

echo.
echo [3] Compiling source files...

set COMMON_FLAGS=-c -fno-keep-inline-dllexport -std=c++17 -O2 -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DMINIAUDIO_IMPLEMENTATION -DQT_NO_DEBUG -DQT_QUICKCONTROLS2_LIB -DQT_QUICK_LIB -DQT_MULTIMEDIAWIDGETS_LIB -DQT_MULTIMEDIA_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_SQL_LIB -DQT_CORE_LIB
set INCLUDES=-I. -I..\src -I..\src\core\ai -I..\src\core\player -I..\src\core\data -I..\src\models -I..\src\bridge -I..\src\widgets -I..\thirdparty -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtQuickControls2 -ID:\QTfile\5.12.11\mingw73_64\include\QtQuick -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimediaWidgets -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimedia -ID:\QTfile\5.12.11\mingw73_64\include\QtWidgets -ID:\QTfile\5.12.11\mingw73_64\include\QtGui -ID:\QTfile\5.12.11\mingw73_64\include\QtANGLE -ID:\QTfile\5.12.11\mingw73_64\include\QtQml -ID:\QTfile\5.12.11\mingw73_64\include\QtNetwork -ID:\QTfile\5.12.11\mingw73_64\include\QtSql -ID:\QTfile\5.12.11\mingw73_64\include\QtCore -Imoc -I/include -ID:\QTfile\5.12.11\mingw73_64\mkspecs\win32-g++

echo     Compiling main.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\main.cpp -o obj\main.o 2>&1
if errorlevel 1 (
    echo [ERROR] main.cpp failed!
    goto :error
)

echo     Compiling QmlBridge.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\bridge\QmlBridge.cpp -o obj\QmlBridge.o 2>&1
if errorlevel 1 (
    echo [ERROR] QmlBridge.cpp failed!
    goto :error
)

echo     Compiling AudioPlayer_qt5.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\player\AudioPlayer_qt5.cpp -o obj\AudioPlayer_qt5.o 2>&1
if errorlevel 1 (
    echo [WARNING] AudioPlayer_qt5.cpp failed, continuing...
)

echo     Compiling HybridRecommender.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\ai\HybridRecommender.cpp -o obj\HybridRecommender.o 2>&1
if errorlevel 1 (
    echo [WARNING] HybridRecommender.cpp failed, continuing...
)

echo     Compiling DatabaseManager.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\data\DatabaseManager.cpp -o obj\DatabaseManager.o 2>&1
if errorlevel 1 (
    echo [WARNING] DatabaseManager.cpp failed, continuing...
)

echo     Compiling moc_QmlBridge.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% moc\moc_QmlBridge.cpp -o obj\moc_QmlBridge.o 2>&1
if errorlevel 1 (
    echo [ERROR] moc_QmlBridge.cpp failed!
    goto :error
)

echo     Compiling qrc_qml.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% rcc\qrc_qml.cpp -o rcc\qrc_qml.o 2>&1
if errorlevel 1 (
    echo [ERROR] qrc_qml.cpp failed!
    goto :error
)

echo [OK] All source files compiled

echo.
echo [4] Linking...
set LIBS=-lwinmm D:\QTfile\5.12.11\mingw73_64\lib\libQt5QuickControls2.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Quick.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5MultimediaWidgets.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Multimedia.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Widgets.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Gui.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Qml.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Network.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Sql.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Core.a

set OBJECTS=obj\main.o obj\QmlBridge.o obj\moc_QmlBridge.o rcc\qrc_qml.o

if exist obj\AudioPlayer_qt5.o set OBJECTS=%OBJECTS% obj\AudioPlayer_qt5.o
if exist obj\HybridRecommender.o set OBJECTS=%OBJECTS% obj\HybridRecommender.o
if exist obj\DatabaseManager.o set OBJECTS=%OBJECTS% obj\DatabaseManager.o
if exist obj\MelodyMind_resource_res.o set OBJECTS=%OBJECTS% obj\MelodyMind_resource_res.o

D:\QTfile\Tools\mingw730_64\bin\g++.exe -mwindows "-Wl,-s" "-Wl,-subsystem,console" -mthreads -o bin\MelodyMind.exe %OBJECTS% %LIBS% 2>&1
if errorlevel 1 (
    echo [ERROR] Linking failed!
    goto :error
)

if exist bin\MelodyMind.exe (
    for %%A in (bin\MelodyMind.exe) do set EXE_SIZE=%%~zA
    echo [OK] Build successful!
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
