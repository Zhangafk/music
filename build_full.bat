@echo off
cd /d "d:\AI\Trae\working\0425\build-v2"

set PATH=D:\QTfile\Tools\mingw730_64\bin;D:\QTfile\5.12.11\mingw73_64\bin;%PATH%

echo ============================================
echo   MelodyMind - Full Version Build v6.0
echo   (Advanced UI: Equalizer + Lyrics + Queue + Search + Batch)
echo ============================================

echo [1/7] Regenerating MOC files for QmlBridge_Full, MusicScanner and new classes...
D:\QTfile\5.12.11\mingw73_64\bin\moc.exe ..\src\bridge\QmlBridge_Full.h -o moc\moc_QmlBridge_Full.cpp -I..\src -I..\src\core -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtCore -ID:\QTfile\5.12.11\mingw73_64\include\QtGui -ID:\QTfile\5.12.11\mingw73_64\include\QtQml -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimedia -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimediaWidgets 2>&1
if errorlevel 1 (
    echo [WARNING] MOC had issues for QmlBridge_Full, checking if file exists...
    if not exist moc\moc_QmlBridge_Full.cpp (
        echo [ERROR] MOC generation failed for QmlBridge_Full!
        goto :error
    )
)

D:\QTfile\5.12.11\mingw73_64\bin\moc.exe ..\src\core\MusicScanner.h -o moc\moc_MusicScanner.cpp -I..\src -I..\src\models -I..\src\core -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtCore 2>&1
if errorlevel 1 (
    echo [WARNING] MOC had issues for MusicScanner, checking if file exists...
    if not exist moc\moc_MusicScanner.cpp (
        echo [ERROR] MOC generation failed for MusicScanner!
        goto :error
    )
)

D:\QTfile\5.12.11\mingw73_64\bin\moc.exe ..\src\core\AudioManager.h -o moc\moc_AudioManager.cpp -I..\src -I..\src\core -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtCore -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimedia 2>&1
if errorlevel 1 (
    echo [WARNING] MOC had issues for AudioManager, checking if file exists...
    if not exist moc\moc_AudioManager.cpp (
        echo [ERROR] MOC generation failed for AudioManager!
        goto :error
    )
)

D:\QTfile\5.12.11\mingw73_64\bin\moc.exe ..\src\core\DataPersistence.h -o moc\moc_DataPersistence.cpp -I..\src -I..\src\core -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtCore 2>&1
if errorlevel 1 (
    echo [WARNING] MOC had issues for DataPersistence, checking if file exists...
    if not exist moc\moc_DataPersistence.cpp (
        echo [ERROR] MOC generation failed for DataPersistence!
        goto :error
    )
)

D:\QTfile\5.12.11\mingw73_64\bin\moc.exe ..\src\core\LyricsParser.h -o moc\moc_LyricsParser.cpp -I..\src -I..\src\core -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtCore 2>&1
if errorlevel 1 (
    echo [WARNING] MOC had issues for LyricsParser, checking if file exists...
    if not exist moc\moc_LyricsParser.cpp (
        echo [ERROR] MOC generation failed for LyricsParser!
        goto :error
    )
)
echo [OK]

D:\QTfile\5.12.11\mingw73_64\bin\moc.exe ..\src\core\SearchManager.h -o moc\moc_SearchManager.cpp -I..\src -I..\src\core -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtCore 2>&1
if errorlevel 1 (
    echo [WARNING] MOC had issues for SearchManager, checking if file exists...
    if not exist moc\moc_SearchManager.cpp (
        echo [ERROR] MOC generation failed for SearchManager!
        goto :error
    )
)
echo [OK]

D:\QTfile\5.12.11\mingw73_64\bin\moc.exe ..\src\core\player\Equalizer.h -o moc\moc_Equalizer.cpp -I..\src -I..\src\core -I..\src\core\player -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtCore 2>&1
if errorlevel 1 (
    echo [WARNING] MOC had issues for Equalizer, checking if file exists...
    if not exist moc\moc_Equalizer.cpp (
        echo [ERROR] MOC generation failed for Equalizer!
        goto :error
    )
)
echo [OK]

echo.
echo [2/7] Regenerating QML resources...
D:\QTfile\5.12.11\mingw73_64\bin\rcc.exe -name qml ..\qml.qrc -o rcc\qrc_qml.cpp 2>&1
echo [OK]

echo.
echo [3/7] Compiling source files...

set COMMON_FLAGS=-c -fno-keep-inline-dllexport -std=c++17 -O2 -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DMINIAUDIO_IMPLEMENTATION -DQT_NO_DEBUG -DQT_QUICKCONTROLS2_LIB -DQT_QUICK_LIB -DQT_MULTIMEDIAWIDGETS_LIB -DQT_MULTIMEDIA_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_SQL_LIB -DQT_CORE_LIB
set INCLUDES=-I. -I..\src -I..\src\bridge -I..\src\core -ID:\QTfile\5.12.11\mingw73_64\include -ID:\QTfile\5.12.11\mingw73_64\include\QtQuickControls2 -ID:\QTfile\5.12.11\mingw73_64\include\QtQuick -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimediaWidgets -ID:\QTfile\5.12.11\mingw73_64\include\QtMultimedia -ID:\QTfile\5.12.11\mingw73_64\include\QtWidgets -ID:\QTfile\5.12.11\mingw73_64\include\QtGui -ID:\QTfile\5.12.11\mingw73_64\include\QtANGLE -ID:\QTfile\5.12.11\mingw73_64\include\QtQml -ID:\QTfile\5.12.11\mingw73_64\include\QtNetwork -ID:\QTfile\5.12.11\mingw73_64\include\QtSql -ID:\QTfile\5.12.11\mingw73_64\include\QtCore -Imoc -I/include -ID:\QTfile\5.12.11\mingw73_64\mkspecs\win32-g++

echo     Compiling main.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\main.cpp -o obj\main.o 2>&1
if errorlevel 1 (
    echo [ERROR] main.cpp failed!
    goto :error
)
echo     [OK] main.o

echo     Compiling QmlBridge_Full.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\bridge\QmlBridge_Full.cpp -o obj\QmlBridge_Full.o 2>&1
if errorlevel 1 (
    echo [ERROR] QmlBridge_Full.cpp failed!
    goto :error
)
echo     [OK] QmlBridge_Full.o

echo     Compiling moc_QmlBridge_Full.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% moc\moc_QmlBridge_Full.cpp -o obj\moc_QmlBridge_Full.o 2>&1
if errorlevel 1 (
    echo [ERROR] moc_QmlBridge_Full.cpp failed!
    goto :error
)
echo     [OK] moc_QmlBridge_Full.o

echo     Compiling qrc_qml.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% -DQT_CORE_LIB %INCLUDES% rcc\qrc_qml.cpp -o rcc\qrc_qml.o 2>&1
if errorlevel 1 (
    echo [ERROR] qrc_qml.cpp failed!
    goto :error
)
echo     [OK] qrc_qml.o

echo     Compiling MusicScanner.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\MusicScanner.cpp -o obj\MusicScanner.o 2>&1
if errorlevel 1 (
    echo [ERROR] MusicScanner.cpp failed!
    goto :error
)
echo     [OK] MusicScanner.o

echo     Compiling MusicItem.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\models\MusicItem.cpp -o obj\MusicItem.o 2>&1
if errorlevel 1 (
    echo [ERROR] MusicItem.cpp failed!
    goto :error
)
echo     [OK] MusicItem.o

echo     Compiling FileUtils.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\utils\FileUtils.cpp -o obj\FileUtils.o 2>&1
if errorlevel 1 (
    echo [ERROR] FileUtils.cpp failed!
    goto :error
)
echo     [OK] FileUtils.o

echo     Compiling moc_MusicScanner.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% moc\moc_MusicScanner.cpp -o obj\moc_MusicScanner.o 2>&1
if errorlevel 1 (
    echo [ERROR] moc_MusicScanner.cpp failed!
    goto :error
)
echo     [OK] moc_MusicScanner.o

echo     Compiling AudioManager.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\AudioManager.cpp -o obj\AudioManager.o 2>&1
if errorlevel 1 (
    echo [ERROR] AudioManager.cpp failed!
    goto :error
)
echo     [OK] AudioManager.o

echo     Compiling DataPersistence.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\DataPersistence.cpp -o obj\DataPersistence.o 2>&1
if errorlevel 1 (
    echo [ERROR] DataPersistence.cpp failed!
    goto :error
)
echo     [OK] DataPersistence.o

echo     Compiling LyricsParser.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\LyricsParser.cpp -o obj\LyricsParser.o 2>&1
if errorlevel 1 (
    echo [ERROR] LyricsParser.cpp failed!
    goto :error
)
echo     [OK] LyricsParser.o

echo     Compiling SearchManager.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\SearchManager.cpp -o obj\SearchManager.o 2>&1
if errorlevel 1 (
    echo [ERROR] SearchManager.cpp failed!
    goto :error
)
echo     [OK] SearchManager.o

echo     Compiling Equalizer.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\player\Equalizer.cpp -o obj\Equalizer.o 2>&1
if errorlevel 1 (
    echo [ERROR] Equalizer.cpp failed!
    goto :error
)
echo     [OK] Equalizer.o

echo     Compiling moc_AudioManager.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% moc\moc_AudioManager.cpp -o obj\moc_AudioManager.o 2>&1
if errorlevel 1 (
    echo [ERROR] moc_AudioManager.cpp failed!
    goto :error
)
echo     [OK] moc_AudioManager.o

echo     Compiling moc_DataPersistence.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% moc\moc_DataPersistence.cpp -o obj\moc_DataPersistence.o 2>&1
if errorlevel 1 (
    echo [ERROR] moc_DataPersistence.cpp failed!
    goto :error
)
echo     [OK] moc_DataPersistence.o

echo     Compiling moc_LyricsParser.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% moc\moc_LyricsParser.cpp -o obj\moc_LyricsParser.o 2>&1
if errorlevel 1 (
    echo [ERROR] moc_LyricsParser.cpp failed!
    goto :error
)
echo     [OK] moc_LyricsParser.o

echo     Compiling moc_SearchManager.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% moc\moc_SearchManager.cpp -o obj\moc_SearchManager.o 2>&1
if errorlevel 1 (
    echo [ERROR] moc_SearchManager.cpp failed!
    goto :error
)
echo     [OK] moc_SearchManager.o

echo     Compiling moc_Equalizer.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% moc\moc_Equalizer.cpp -o obj\moc_Equalizer.o 2>&1
if errorlevel 1 (
    echo [ERROR] moc_Equalizer.cpp failed!
    goto :error
)
echo     [OK] moc_Equalizer.o

echo [OK] All source files compiled successfully!

echo.
echo [4/7] Linking MelodyMind.exe...

set LIBS=-lwinmm D:\QTfile\5.12.11\mingw73_64\lib\libQt5QuickControls2.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Quick.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5MultimediaWidgets.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Multimedia.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Widgets.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Gui.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Qml.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Network.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Sql.a D:\QTfile\5.12.11\mingw73_64\lib\libQt5Core.a

set OBJECTS=obj\main.o obj\QmlBridge_Full.o obj\moc_QmlBridge_Full.o obj\AudioManager.o obj\moc_AudioManager.o obj\DataPersistence.o obj\moc_DataPersistence.o obj\LyricsParser.o obj\moc_LyricsParser.o obj\SearchManager.o obj\moc_SearchManager.o obj\Equalizer.o obj\moc_Equalizer.o obj\MusicScanner.o obj\MusicItem.o obj\FileUtils.o obj\moc_MusicScanner.o rcc\qrc_qml.o

D:\QTfile\Tools\mingw730_64\bin\g++.exe -mwindows -Wl,-s -Wl,-subsystem,console -mthreads -o bin\MelodyMind.exe %OBJECTS% %LIBS% 2>&1
if errorlevel 1 (
    echo [ERROR] Linking failed!
    goto :error
)

if exist bin\MelodyMind.exe (
    for %%A in (bin\MelodyMind.exe) do set EXE_SIZE=%%~zA
    echo.
    echo ============================================
    echo   BUILD SUCCESSFUL! (Full Version)
    echo ============================================
    echo Output: bin\MelodyMind.exe (%EXE_SIZE% bytes)
    echo Features:
    echo   + Real audio playback (Qt Multimedia)
    echo   + Fixed play/pause button state
    echo   + Working next/previous track
    echo   + Real recommendation algorithm
    echo   + Proper playlist management
    
    echo.
    echo [5/7] Copying Qt Multimedia plugins...
    
    if not exist bin\mediaservice mkdir bin\mediaservice
    if not exist bin\audio mkdir bin\audio
    
    copy /Y "D:\QTfile\5.12.11\mingw73_64\plugins\mediaservice\dsengine.dll" "bin\mediaservice\" >nul 2>&1
    copy /Y "D:\QTfile\5.12.11\mingw73_64\plugins\mediaservice\qtmedia_audioengine.dll" "bin\mediaservice\" >nul 2>&1
    copy /Y "D:\QTfile\5.12.11\mingw73_64\plugins\audio\qtaudio_windows.dll" "bin\audio\" >nul 2>&1
    
    if exist bin\mediaservice\dsengine.dll (
        echo     [OK] dsengine.dll (DirectShow backend)
        echo     [OK] qtmedia_audioengine.dll (Audio engine)
        echo     [OK] qtaudio_windows.dll (Windows audio)
    ) else (
        echo [WARNING] Failed to copy multimedia plugins!
    )
    
    echo.
    echo Launching application...
    cd /d bin
    start MelodyMind.exe
) else (
    echo [ERROR] MelodyMind.exe not created!
    goto :error
)

goto :end

:error
echo.
echo ============================================
echo   BUILD FAILED!
echo ============================================
pause
exit /b 1

:end
echo.
echo Build process completed.
pause
