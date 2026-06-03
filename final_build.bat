@echo off
setlocal enabledelayedexpansion

set TEMP=d:\AI\Trae\working\0425\build-v2\temp
set TMP=d:\AI\Trae\working\0425\build-v2\temp
mkdir %TEMP% 2>nul

set PATH=D:\QTfile\Tools\mingw730_64\bin;D:\QTfile\5.12.11\mingw73_64\bin;%PATH%

cd /d "d:\AI\Trae\working\0425\build-v2"

echo ============================================
echo   MelodyMind - Final Build with All Fixes
echo ============================================

echo [1] Cleaning old object files...
if exist obj\main.o del /q obj\main.o
if exist obj\QmlBridge.o del /q obj\QmlBridge.o
if exist rcc\qrc_qml.o del /q rcc\qrc_qml.o
if exist rcc\qrc_qml.cpp del /q rcc\qrc_qml.cpp
if exist bin\MelodyMind.exe del /q bin\MelodyMind.exe
echo [OK] Cleaned

echo.
echo [2] Regenerating QML resources (with new images)...
D:\QTfile\5.12.11\mingw73_64\bin\rcc.exe -name qml ..\qml.qrc -o rcc\qrc_qml.cpp 2>&1
for %%A in (rcc\qrc_qml.cpp) do set RCC_SIZE=%%~zA
echo [INFO] QML resource size: %RCC_SIZE% bytes
echo [OK]

echo.
echo [3] Compiling main.cpp and QmlBridge...
D:\QTfile\Tools\mingw730_64\bin\g++.exe -c -fno-keep-inline-dllexport -std=c++17 -O2 -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DMINIAUDIO_IMPLEMENTATION -DQT_NO_DEBUG -DQT_QUICKCONTROLS2_LIB -DQT_QUICK_LIB -DQT_MULTIMEDIAWIDGETS_LIB -DQT_MULTIMEDIA_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_SQL_LIB -DQT_CORE_LIB -I. -I..\src -I..\src\core\ai -I..\src\core\player -I..\src\core\data -I..\src\models -I..\src\bridge -I..\src\widgets -I..\thirdparty -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtQuickControls2 -ID:\QTfile\5.12.11\mingw73_64\include\QtQuick -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimediaWidgets -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimedia -ID:\QTfile\5.12.11\mingw73_64\include\QtWidgets -ID:\QTfile\5.12.11\mingw73_64\include\QtGui -ID:\QTfile\5.12.11\mingw73_64\include\QtANGLE -ID:\QTfile\5.12.11\mingw73_64\include\QtQml -ID:\QTfile\5.12.11\mingw73_64\include\QtNetwork -ID:\QTfile\5.12.11\mingw73_64\include\QtSql -ID:\QTfile\5.12.11\mingw73_64\include\QtCore -Imoc -I/include -ID:\QTfile\5.12.11\mingw73_64\mkspecs\win32-g++ ..\src\main.cpp -o obj\main.o 2>&1
if errorlevel 1 (
    echo [ERROR] main.cpp failed!
    goto :error
)
echo [OK] main.o

D:\QTfile\Tools\mingw730_64\bin\g++.exe -c -fno-keep-inline-dllexport -std=c++17 -O2 -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DMINIAUDIO_IMPLEMENTATION -DQT_NO_DEBUG -DQT_QUICKCONTROLS2_LIB -DQT_QUICK_LIB -DQT_MULTIMEDIAWIDGETS_LIB -DQT_MULTIMEDIA_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_SQL_LIB -DQT_CORE_LIB -I. -I..\src -I..\src\core\ai -I..\src\core\player -I..\src\core\data -I..\src\models -I..\src\bridge -I..\src\widgets -I..\thirdparty -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtQuickControls2 -ID:\QTfile\5.12.11\mingw73_64\include\QtQuick -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimediaWidgets -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimedia -ID:\QTfile\5.12.11\mingw73_64\include\QtWidgets -ID:\QTfile\5.12.11\mingw73_64\include\QtGui -ID:\QTfile\5.12.11\mingw73_64\include\QtANGLE -ID:\QTfile\5.12.11\mingw73_64\include\QtQml -ID:\QTfile\5.12.11\mingw73_64\include\QtNetwork -ID:\QTfile\5.12.11\mingw73_64\include\QtSql -ID:\QTfile\5.12.11\mingw73_64\include\QtCore -Imoc -I/include -ID:\QTfile\5.12.11\mingw73_64\mkspecs\win32-g++ ..\src\bridge\QmlBridge.cpp -o obj\QmlBridge.o 2>&1
if errorlevel 1 (
    echo [ERROR] QmlBridge.cpp failed!
    goto :error
)
echo [OK] QmlBridge.o

echo.
echo [3b] Compiling MOC files (Qt meta-objects)...
D:\QTfile\Tools\mingw730_64\bin\g++.exe -c -fno-keep-inline-dllexport -std=c++17 -O2 -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DMINIAUDIO_IMPLEMENTATION -DQT_NO_DEBUG -DQT_QUICKCONTROLS2_LIB -DQT_QUICK_LIB -DQT_MULTIMEDIAWIDGETS_LIB -DQT_MULTIMEDIA_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_SQL_LIB -DQT_CORE_LIB -I. -I..\src -I..\src\core\ai -I..\src\core\player -I..\src\core\data -I..\src\models -I..\src\bridge -I..\src\widgets -I..\thirdparty -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtQuickControls2 -ID:\QTfile\5.12.11\mingw73_64\include\QtQuick -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimediaWidgets -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimedia -ID:\QTfile\5.12.11\mingw73_64\include\QtWidgets -ID:\QTfile\5.12.11\mingw73_64\include\QtGui -ID:\QTfile\5.12.11\mingw73_64\include\QtANGLE -ID:\QTfile\5.12.11\mingw73_64\include\QtQml -ID:\QTfile\5.12.11\mingw73_64\include\QtNetwork -ID:\QTfile\5.12.11\mingw73_64\include\QtSql -ID:\QTfile\5.12.11\mingw73_64\include\QtCore -Imoc -I/include -ID:\QTfile\5.12.11\mingw73_64\mkspecs\win32-g++ moc\moc_QmlBridge.cpp -o obj\moc_QmlBridge.o 2>&1
if errorlevel 1 (
    echo [ERROR] moc_QmlBridge.cpp failed!
    goto :error
)
echo [OK] moc_QmlBridge.o

echo.
echo [4] Compiling QML resources...
D:\QTfile\Tools\mingw730_64\bin\g++.exe -c -fno-keep-inline-dllexport -std=c++17 -O2 -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DMINIAUDIO_IMPLEMENTATION -DQT_NO_DEBUG -DQT_CORE_LIB -I. -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtCore -Imoc -I/include -ID:\QTfile\5.12.11\mingw73_64\mkspecs\win32-g++ rcc\qrc_qml.cpp -o rcc\qrc_qml.o 2>&1
if errorlevel 1 (
    echo [ERROR] qrc_qml.o failed!
    goto :error
)
echo [OK] qrc_qml.o

echo.
echo [5] Linking all objects...
D:\QTfile\Tools\mingw730_64\bin\g++.exe -mwindows "-Wl,-s" "-Wl,-subsystem,console" -mthreads -o bin\MelodyMind.exe @object_script.MelodyMind.Release -lwinmm D:\QTfile\5.12.11\mingw73_64\lib\libQt5QuickControls2.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Quick.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5MultimediaWidgets.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Multimedia.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Widgets.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Gui.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Qml.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Network.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Sql.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Core.a obj\MelodyMind_resource_res.o 2>&1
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
