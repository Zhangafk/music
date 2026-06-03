@echo off
setlocal enabledelayedexpansion

REM Set temp directories to avoid Chinese character path issues
set TEMP=%PROJECT_DIR%\build-v2\temp
set TMP=%PROJECT_DIR%\build-v2\temp

echo ============================================
echo   MelodyMind v2.0 - Build Script v4 (Fixed)
echo ============================================
echo.

set QT_PATH=D:\QTfile\5.12.11\mingw73_64
set MINGW_PATH=D:\QTfile\Tools\mingw730_64
set PROJECT_DIR=d:\AI\Trae\working\0425
set BUILD_DIR=%PROJECT_DIR%\build-v2
set RELEASE_DIR=%BUILD_DIR%\release
set SRC_DIR=%PROJECT_DIR%\src

REM Add tools to PATH so g++.exe and windeployqt.exe can find their components
set PATH=%MINGW_PATH%\bin;%MINGW_PATH%\libexec\gcc\x86_64-w64-mingw32\7.3.0;%QT_PATH%\bin;%PATH%

REM Update TEMP/TMP after PROJECT_DIR is set
set TEMP=%BUILD_DIR%\temp
set TMP=%BUILD_DIR%\temp
mkdir "%TEMP%" 2>nul

cd /d %PROJECT_DIR%

echo [1/7] Cleaning...
if exist "%BUILD_DIR%\obj\*.o" del /q "%BUILD_DIR%\obj\*.o"
if exist "%BUILD_DIR%\rcc\*.cpp" del /q "%BUILD_DIR%\rcc\*.cpp"
if exist "%BUILD_DIR%\rcc\*.o" del /q "%BUILD_DIR%\rcc\*.o"
if exist "%RELEASE_DIR%\MelodyMind.exe" del /q "%RELEASE_DIR%\MelodyMind.exe"
mkdir "%BUILD_DIR%\obj" 2>nul
mkdir "%RELEASE_DIR%" 2>nul
echo [OK]

echo.
echo [2/7] Running qmake (for MOC files only)...
"%QT_PATH%\bin\qmake.exe" "%BUILD_DIR%\MelodyMind_v2_qt5.pro" -spec win32-g++ "CONFIG+=release"
if errorlevel 1 (
    echo [ERROR] qmake failed!
    goto :error
)
echo [OK]

echo.
echo [3/7] Generating QML resources (MANUAL)...
"%QT_PATH%\bin\rcc.exe" -name qml qml.qrc -o "%BUILD_DIR%\rcc\qrc_qml.cpp"
if errorlevel 1 (
    echo [ERROR] rcc failed!
    goto :error
)
for %%A in ("%BUILD_DIR%\rcc\qrc_qml.cpp") do set RCC_SIZE=%%~zA
echo [INFO] QML resource size: %RCC_SIZE% bytes
echo [OK]

echo.
echo [4/7] Compiling main.cpp...
"%MINGW_PATH%\bin\g++.exe" -c -fno-keep-inline-dllexport -std=c++17 -Wall -Wextra -O2 -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DMINIAUDIO_IMPLEMENTATION -DQT_NO_DEBUG -DQT_QUICKCONTROLS2_LIB -DQT_QUICK_LIB -DQT_MULTIMEDIAWIDGETS_LIB -DQT_MULTIMEDIA_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_SQL_LIB -DQT_CORE_LIB -I%BUILD_DIR% -I. -Isrc -Isrc\core\ai -Isrc\core\player -Isrc\core\data -Isrc\models -Isrc\bridge -Isrc\widgets -Ithirdparty -I"%QT_PATH%\include" -I"%QT_PATH%\include\QtQuickControls2" -I"%QT_PATH%\include\QtQuick" -I"%QT_PATH%\include\QtMultimediaWidgets" -I"%QT_PATH%\include\QtMultimedia" -I"%QT_PATH%\include\QtWidgets" -I"%QT_PATH%\include\QtGui" -I"%QT_PATH%\include\QtANGLE" -I"%QT_PATH%\include\QtQml" -I"%QT_PATH%\include\QtNetwork" -I"%QT_PATH%\include\QtSql" -I"%QT_PATH%\include\QtCore" -I%BUILD_DIR%\moc -I/include -I"%QT_PATH%\mkspecs\win32-g++" "%SRC_DIR%\main.cpp" -o "%BUILD_DIR%\obj\main.o"
if errorlevel 1 (
    echo [ERROR] Failed to compile main.cpp
    goto :error
)
echo [OK]

echo.
echo [5/7] Compiling other sources with make...
REM Use make but skip the qrc step by touching the file
copy /y "%BUILD_DIR%\rcc\qrc_qml.cpp" "%BUILD_DIR%\rcc\qrc_qml.cpp.bak" >nul
"%MINGW_PATH%\bin\mingw32-make.exe" -f Makefile.Release -j4
copy /y "%BUILD_DIR%\rcc\qrc_qml.cpp.bak" "%BUILD_DIR%\rcc\qrc_qml.cpp" >nul
del "%BUILD_DIR%\rcc\qrc_qml.cpp.bak" >nul 2>&1
if errorlevel 1 (
    echo [WARNING] make had errors, continuing...
)
echo [OK]

echo.
echo [6/7] Compiling QML resource and linking...
"%MINGW_PATH%\bin\g++.exe" -c -fno-keep-inline-dllexport -std=c++17 -O2 -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DMINIAUDIO_IMPLEMENTATION -DQT_NO_DEBUG -DQT_QUICKCONTROLS2_LIB -DQT_QUICK_LIB -DQT_MULTIMEDIAWIDGETS_LIB -DQT_MULTIMEDIA_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_SQL_LIB -DQT_CORE_LIB -I%BUILD_DIR% -I. -Isrc -Isrc\core\ai -Isrc\core\player -Isrc\core\data -Isrc\models -Isrc\bridge -Isrc\widgets -Ithirdparty -I"%QT_PATH%\include" -I"%QT_PATH%\include\QtCore" -I%BUILD_DIR%\moc -I/include -I"%QT_PATH%\mkspecs\win32-g++" "%BUILD_DIR%\rcc\qrc_qml.cpp" -o "%BUILD_DIR%\rcc\qrc_qml.o"

if errorlevel 1 (
    echo [ERROR] Failed to compile qrc_qml.o
    goto :error
)

"%MINGW_PATH%\bin\g++.exe" -mwindows "-Wl,-s" "-Wl,-subsystem,console" -mthreads -o "%RELEASE_DIR%\MelodyMind.exe" @object_script.MelodyMind.Release -lwinmm "%QT_PATH%\lib\libQt5QuickControls2.a" "%QT_PATH%\lib\libQt5Quick.a" "%QT_PATH%\lib\libQt5MultimediaWidgets.a" "%QT_PATH%\lib\libQt5Multimedia.a" "%QT_PATH%\lib\libQt5Widgets.a" "%QT_PATH%\lib\libQt5Gui.a" "%QT_PATH%\lib\libQt5Qml.a" "%QT_PATH%\lib\libQt5Network.a" "%QT_PATH%\lib\libQt5Sql.a" "%QT_PATH%\lib\libQt5Core.a" "%BUILD_DIR%\obj\MelodyMind_resource_res.o" "%BUILD_DIR%\rcc\qrc_qml.o"

if errorlevel 1 (
    echo [ERROR] Linking failed!
    goto :error
)

for %%A in ("%RELEASE_DIR%\MelodyMind.exe") do set EXE_SIZE=%%~zA
echo [OK] MelodyMind.exe created (%EXE_SIZE% bytes)

echo.
echo [7/7] Copying dependencies...
copy /y "%QT_PATH%\bin\Qt5Core.dll" "%RELEASE_DIR%\" >nul
copy /y "%QT_PATH%\bin\Qt5Gui.dll" "%RELEASE_DIR%\" >nul
copy /y "%QT_PATH%\bin\Qt5Widgets.dll" "%RELEASE_DIR%\" >nul
copy /y "%QT_PATH%\bin\Qt5Qml.dll" "%RELEASE_DIR%\" >nul
copy /y "%QT_PATH%\bin\Qt5Quick.dll" "%RELEASE_DIR%\" >nul
copy /y "%QT_PATH%\bin\Qt5QuickControls2.dll" "%RELEASE_DIR%\" >nul
copy /y "%QT_PATH%\bin\Qt5Multimedia.dll" "%RELEASE_DIR%\" >nul
copy /y "%QT_PATH%\bin\Qt5MultimediaWidgets.dll" "%RELEASE_DIR%\" >nul
copy /y "%QT_PATH%\bin\Qt5Network.dll" "%RELEASE_DIR%\" >nul
copy /y "%QT_PATH%\bin\Qt5Sql.dll" "%RELEASE_DIR%\" >nul
copy /y "%QT_PATH%\bin\Qt5Svg.dll" "%RELEASE_DIR%\" >nul
copy /y "%MINGW_PATH%\bin\libgcc_s_seh-1.dll" "%RELEASE_DIR%\" >nul
copy /y "%MINGW_PATH%\bin\libstdc++-6.dll" "%RELEASE_DIR%\" >nul
copy /y "%MINGW_PATH%\bin\libwinpthread-1.dll" "%RELEASE_DIR%\" >nul
copy /y "%MINGW_PATH%\bin\libssp-0.dll" "%RELEASE_DIR%\" >nul
mkdir "%RELEASE_DIR%\platforms" 2>nul
copy /y "%QT_PATH%\plugins\platforms\qwindows.dll" "%RELEASE_DIR%\platforms\" >nul
mkdir "%RELEASE_DIR%\imageformats" 2>nul
copy /y "%QT_PATH%\plugins\imageformats\*.dll" "%RELEASE_DIR%\imageformats\" >nul
mkdir "%RELEASE_DIR%\qml" 2>nul
if exist "%QT_PATH%\qml\QtQuick" xcopy /e /i /y "%QT_PATH%\qml\QtQuick" "%RELEASE_DIR%\qml\QtQuick\" >nul
if exist "%QT_PATH%\qml\QtQuick.2" xcopy /e /i /y "%QT_PATH%\qml\QtQuick.2" "%RELEASE_DIR%\qml\QtQuick.2\" >nul
if exist "%QT_PATH%\qml\Qt" xcopy /e /i /y "%QT_PATH%\qml\Qt" "%RELEASE_DIR%\qml\Qt\" >nul
echo [OK]

echo.
echo ============================================
echo   BUILD SUCCESSFUL!
echo ============================================
echo.
echo Output: %RELEASE_DIR%\MelodyMind.exe
echo Size: %EXE_SIZE% bytes
echo.

cd /d "%RELEASE_DIR%"
start "" "MelodyMind.exe"

echo Application started! Check if window appears correctly.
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
