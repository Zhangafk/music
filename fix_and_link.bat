@echo off
REM ============================================================
REM  MelodyMind v2.0 - 手动链接脚本（修复 QML 资源问题）
REM ============================================================

set QT_PATH=D:\QTfile\5.12.11\mingw73_64
set MINGW_PATH=D:\QTfile\Tools\mingw730_64
set PROJECT_DIR=d:\AI\Trae\working\0425
set BUILD_DIR=%PROJECT_DIR%\build-v2

echo.
echo ========================================
echo   修复 QML 资源并重新链接
echo ========================================
echo.

cd /d %PROJECT_DIR%

REM Step 1: 手动生成正确的 qrc 文件
echo [1/4] 生成 QML 资源文件...
"%QT_PATH%\bin\rcc.exe" -name qml qml.qrc -o "%BUILD_DIR%\rcc\qrc_qml.cpp"
if errorlevel 1 (
    echo [错误] rcc 失败！
    pause
    exit /b 1
)
echo ✅ qrc_qml.cpp 已生成 (%~zBUILD_DIR%\rcc\qrc_qml.cpp% 字节)

REM Step 2: 编译 qrc 文件
echo.
echo [2/4] 编译 QML 资源...
"%MINGW_PATH%\bin\g++.exe" -c -fno-keep-inline-dllexport -std=c++17 -Wall -Wextra -O2 -std=gnu++1z -fexceptions -mthreads -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DMINIAUDIO_IMPLEMENTATION -DQT_NO_DEBUG -DUNICODE -D_UNICODE -DQT_QUICKCONTROLS2_LIB -DQT_QUICK_LIB -DQT_MULTIMEDIAWIDGETS_LIB -DQT_MULTIMEDIA_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_SQL_LIB -DQT_CORE_LIB -I%BUILD_DIR% -I. -Isrc -Isrc\core\ai -Isrc\core\player -Isrc\core\data -Isrc\models -Isrc\bridge -Isrc\widgets -Ithirdparty -I"%QT_PATH%\include" -I"%QT_PATH%\include\QtQuickControls2" -I"%QT_PATH%\include\QtQuick" -I"%QT_PATH%\include\QtMultimediaWidgets" -I"%QT_PATH%\include\QtMultimedia" -I"%QT_PATH%\include\QtWidgets" -I"%QT_PATH%\include\QtGui" -I"%QT_PATH%\include\QtANGLE" -I"%QT_PATH%\include\QtQml" -I"%QT_PATH%\include\QtNetwork" -I"%QT_PATH%\include\QtSql" -I"%QT_PATH%\include\QtCore" -I%BUILD_DIR%\moc -I/include -I"%QT_PATH%\mkspecs\win32-g++" "%BUILD_DIR%\rcc\qrc_qml.cpp" -o "%BUILD_DIR%\rcc\qrc_qml.o"
if errorlevel 1 (
    echo [错误] 编译 qrc_qml.o 失败！
    pause
    exit /b 1
)
echo ✅ qrc_qml.o 已编译

REM Step 3: 链接生成 exe
echo.
echo [3/4] 链接生成 MelodyMind.exe...
"%MINGW_PATH%\bin\g++.exe" -mwindows -Wl,-s -Wl,-subsystem,console -mthreads -o "%BUILD_DIR%\release\MelodyMind.exe" "%BUILD_DIR%\obj\main.o" "%BUILD_DIR%\obj\MusicScanner.o" "%BUILD_DIR%\obj\AudioPlayer_qt5.o" "%BUILD_DIR%\obj\GenreTagger.o" "%BUILD_DIR%\obj\Recommender.o" "%BUILD_DIR%\obj\DataManager.o" "%BUILD_DIR%\obj\MusicItem.o" "%BUILD_DIR%\obj\UserPreferences.o" "%BUILD_DIR%\obj\UserProfile.o" "%BUILD_DIR%\obj\Playlist.o" "%BUILD_DIR%\obj\AudioFeatures.o" "%BUILD_DIR%\obj\BehaviorEvent.o" "%BUILD_DIR%\obj\BehaviorAnalyzer.o" "%BUILD_DIR%\obj\AudioFeatureExtractor.o" "%BUILD_DIR%\obj\DatabaseManager.o" "%BUILD_DIR%\obj\BehaviorRepository.o" "%BUILD_DIR%\obj\FeatureRepository.o" "%BUILD_DIR%\obj\FileUtils.o" "%BUILD_DIR%\obj\JsonHelper.o" "%BUILD_DIR%\obj\QmlBridge.o" "%BUILD_DIR%\obj\SongListModel.o" "%BUILD_DIR%\obj\PlaylistModel.o" "%BUILD_DIR%\obj\RecommendationModel.o" "%BUILD_DIR%\obj\MainWindow.o" "%BUILD_DIR%\obj\HomeTab.o" "%BUILD_DIR%\obj\LibraryTab.o" "%BUILD_DIR%\obj\RecommendTab.o" "%BUILD_DIR%\obj\SettingsTab.o" "%BUILD_DIR%\obj\BottomTabBar.o" "%BUILD_DIR%\obj\PlayerControlBar.o" "%BUILD_DIR%\rcc\qrc_qml.o" "%BUILD_DIR%\obj\MelodyMind_resource_res.o" "%BUILD_DIR%\moc\moc_MusicScanner.o" "%BUILD_DIR%\moc\moc_AudioPlayer_qt5.o" "%BUILD_DIR%\moc\moc_GenreTagger.o" "%BUILD_DIR%\moc\moc_Recommender.o" "%BUILD_DIR%\moc\moc_DataManager.o" "%BUILD_DIR%\moc\moc\UserProfile.o" "%BUILD_DIR%\moc\moc_Playlist.o" "%BUILD_DIR%\moc\moc_AudioFeatures.o" "%BUILD_DIR%\moc\moc_BehaviorAnalyzer.o" "%BUILD_DIR%\moc\moc_AudioFeatureExtractor.o" "%BUILD_DIR%\moc\moc_DatabaseManager.o" "%BUILD_DIR%\moc\moc_BehaviorRepository.o" "%BUILD_DIR%\moc\moc_FeatureRepository.o" "%BUILD_DIR%\moc\moc_QmlBridge.o" "%BUILD_DIR%\moc\moc_SongListModel.o" "%BUILD_DIR%\moc\moc_PlaylistModel.o" "%BUILD_DIR%\moc\moc_RecommendationModel.o" "%BUILD_DIR%\moc\moc_MainWindow.o" "%BUILD_DIR%\moc\moc_HomeTab.o" "%BUILD_DIR%\moc\moc_LibraryTab.o" "%BUILD_DIR%\moc\moc_RecommendTab.o" "%BUILD_DIR%\moc\moc_SettingsTab.o" "%BUILD_DIR%\moc\moc_BottomTabBar.o" "%BUILD_DIR%\moc\moc_PlayerControlBar.o" -lwinmm "%QT_PATH%\lib\libQt5QuickControls2.a" "%QT_PATH%\lib\libQt5Quick.a" "%QT_PATH%\lib\libQt5MultimediaWidgets.a" "%QT_PATH%\lib\libQt5Multimedia.a" "%QT_PATH%\lib\libQt5Widgets.a" "%QT_PATH%\lib\libQt5Gui.a" "%QT_PATH%\lib\libQt5Qml.a" "%QT_PATH%\lib\libQt5Network.a" "%QT_PATH%\lib\libQt5Sql.a" "%QT_PATH%\lib\libQt5Core.a"
if errorlevel 1 (
    echo [错误] 链接失败！
    pause
    exit /b 1
)

REM Step 4: 验证
echo.
echo [4/4] 验证结果...
if exist "%BUILD_DIR%\release\MelodyMind.exe" (
    echo ✅✅✅ 链接成功！
    for %%A in ("%BUILD_DIR%\release\MelodyMind.exe") do echo    大小: %%~zA 字节
) else (
    echo ❌ exe 未生成！
    pause
    exit /b 1
)

echo.
echo ========================================
echo   🎉 完成！可以运行程序了
echo ========================================
echo.
echo 输出位置: %BUILD_DIR%\release\MelodyMind.exe
echo.

pause
