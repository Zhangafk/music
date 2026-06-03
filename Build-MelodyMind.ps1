# MelodyMind v2.0 - Final Build Script (Manual Compilation)
$ErrorActionPreference = "Stop"

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "  MelodyMind v2.0 - Final Build" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""

# Configuration
$QT_PATH = "D:\QTfile\5.12.11\mingw73_64"
$MINGW_PATH = "D:\QTfile\Tools\mingw730_64"
$PROJECT_DIR = "d:\AI\Trae\working\0425"
$BUILD_DIR = "$PROJECT_DIR\build-v2"
$RELEASE_DIR = "$BUILD_DIR\release"
$SRC_DIR = "$PROJECT_DIR\src"

# Set environment
$env:Path = "$MINGW_PATH\bin;$QT_PATH\bin;" + $env:Path

Set-Location $PROJECT_DIR

# Compiler flags
$CXXFLAGS = @(
    "-c", "-fno-keep-inline-dllexport", "-std=c++17", "-O2",
    "-DUNICODE", "-D_UNICODE", "-DWIN32", "-DMINGW_HAS_SECURE_API=1",
    "-DMINIAUDIO_IMPLEMENTATION", "-DQT_NO_DEBUG",
    "-DQT_QUICKCONTROLS2_LIB", "-DQT_QUICK_LIB", "-DQT_MULTIMEDIAWIDGETS_LIB",
    "-DQT_MULTIMEDIA_LIB", "-DQT_WIDGETS_LIB", "-DQT_GUI_LIB", "-DQT_QML_LIB",
    "-DQT_NETWORK_LIB", "-DQT_SQL_LIB", "-DQT_CORE_LIB"
)

$INCLUDES = @(
    "-I$BUILD_DIR", "-I.", "-Isrc",
    "-Isrc\core\ai", "-Isrc\core\player", "-Isrc\core\data",
    "-Isrc\models", "-Isrc\bridge", "-Isrc\widgets", "-Ithirdparty",
    "-I$QT_PATH\include",
    "-I$QT_PATH\include\QtQuickControls2", "-I$QT_PATH\include\QtQuick",
    "-I$QT_PATH\include\QtMultimediaWidgets", "-I$QT_PATH\include\QtMultimedia",
    "-I$QT_PATH\include\QtWidgets", "-I$QT_PATH\include\QtGui",
    "-I$QT_PATH\include\QtANGLE", "-I$QT_PATH\include\QtQml",
    "-I$QT_PATH\include\QtNetwork", "-I$QT_PATH\include\QtSql",
    "-I$QT_PATH\include\QtCore",
    "-I$BUILD_DIR\moc", "-I/include",
    "-I$QT_PATH\mkspecs\win32-g++"
)

function Compile-CPP {
    param([string]$Source, [string]$Output)
    
    $output = & "$MINGW_PATH\bin\g++.exe" $CXXFLAGS $INCLUDES $Source -o $Output 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[ERROR] Failed: $Source" -ForegroundColor Red
        Write-Host $output -ForegroundColor DarkRed
        return $false
    }
    return $true
}

try {
    # Step 1: Clean
    Write-Host "[1/7] Cleaning..." -ForegroundColor Yellow
    if (Test-Path "$BUILD_DIR\obj\*.o") { Remove-Item "$BUILD_DIR\obj\*.o" -Force }
    if (Test-Path "$BUILD_DIR\rcc\*") { Remove-Item "$BUILD_DIR\rcc\*" -Force }
    if (Test-Path "$RELEASE_DIR\MelodyMind.exe") { Remove-Item "$RELEASE_DIR\MelodyMind.exe" -Force }
    New-Item -ItemType Directory -Path "$BUILD_DIR\obj" -Force | Out-Null
    New-Item -ItemType Directory -Path "$BUILD_DIR\rcc" -Force | Out-Null
    New-Item -ItemType Directory -Path "$RELEASE_DIR" -Force | Out-Null
    Write-Host "[OK]" -ForegroundColor Green
    
    # Step 2: qmake for MOC files only
    Write-Host "[2/7] Running qmake for MOC..." -ForegroundColor Yellow
    & "$QT_PATH\bin\qmake.exe" "$BUILD_DIR\MelodyMind_v2_qt5.pro" -spec win32-g++ "CONFIG+=release" | Out-Null
    Write-Host "[OK]" -ForegroundColor Green
    
    # Step 3: Generate QML resources
    Write-Host "[3/7] Generating QML resources..." -ForegroundColor Yellow
    & "$QT_PATH\bin\rcc.exe" -name qml qml.qrc -o "$BUILD_DIR\rcc\qrc_qml.cpp" | Out-Null
    $rccSize = (Get-Item "$BUILD_DIR\rcc\qrc_qml.cpp").Length
    Write-Host "[INFO] Size: $rccSize bytes" -ForegroundColor Gray
    Write-Host "[OK]" -ForegroundColor Green
    
    # Step 4: Compile all sources manually
    Write-Host "[4/7] Compiling sources (this may take a few minutes)..." -ForegroundColor Yellow
    
    $sources = @(
        "main.cpp",
        "core/MusicScanner.cpp", "core/AudioPlayer_qt5.cpp", "core/GenreTagger.cpp",
        "core/Recommender.cpp", "core/DataManager.cpp",
        "models/MusicItem.cpp", "models/UserPreferences.cpp", "models/UserProfile.cpp",
        "models/Playlist.cpp", "models/AudioFeatures.cpp", "models/BehaviorEvent.cpp",
        "core/ai/BehaviorAnalyzer.cpp", "core/ai/AudioFeatureExtractor.cpp",
        "core/data/DatabaseManager.cpp", "core/data/BehaviorRepository.cpp",
        "core/data/FeatureRepository.cpp",
        "utils/FileUtils.cpp", "utils/JsonHelper.cpp",
        "bridge/QmlBridge.cpp",
        "bridge/Models/SongListModel.cpp", "bridge/Models/PlaylistModel.cpp",
        "bridge/Models/RecommendationModel.cpp",
        "MainWindow.cpp",
        "widgets/HomeTab.cpp", "widgets/LibraryTab.cpp", "widgets/RecommendTab.cpp",
        "widgets/SettingsTab.cpp", "widgets/BottomTabBar.cpp", "widgets/PlayerControlBar.cpp"
    )
    
    $failed = @()
    foreach ($src in $sources) {
        $srcFile = "$SRC_DIR\$src"
        $objName = ($src -replace '\\', '_').Replace('.cpp', '.o')
        $objFile = "$BUILD_DIR\obj\$objName"
        
        if (-not (Compile-CPP $srcFile $objFile)) {
            $failed += $src
            Write-Host "[WARN] Failed: $src" -ForegroundColor DarkYellow
        }
    }
    
    if ($failed.Count -gt 0) {
        Write-Host "[WARNING] $($failed.Count) files failed to compile" -ForegroundColor Yellow
    }
    
    # Compile MOC files
    Write-Host "      Compiling MOC files..." -ForegroundColor Gray
    $mocFiles = Get-ChildItem "$BUILD_DIR\moc\moc_*.cpp"
    foreach ($moc in $mocFiles) {
        $objFile = "$BUILD_DIR\obj\$($moc.BaseName).o"
        Compile-CPP $moc.FullName $objFile | Out-Null
    }
    Write-Host "[OK]" -ForegroundColor Green
    
    # Step 5: Compile QML resource
    Write-Host "[5/7] Compiling QML resource..." -ForegroundColor Yellow
    Compile-CPP "$BUILD_DIR\rcc\qrc_qml.cpp" "$BUILD_DIR\rcc\qrc_qml.o" | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Failed to compile QML resource" }
    Write-Host "[OK]" -ForegroundColor Green
    
    # Step 6: Link
    Write-Host "[6/7] Linking..." -ForegroundColor Yellow
    
    # Collect all .o files
    $objects = @()
    foreach ($src in $sources) {
        $objName = ($src -replace '\\', '_').Replace('.cpp', '.o')
        $objects += "$BUILD_DIR\obj\$objName"
    }
    foreach ($moc in $mocFiles) {
        $objects += "$BUILD_DIR\obj\$($moc.BaseName).o"
    }
    $objects += "$BUILD_DIR\rcc\qrc_qml.o"
    if (Test-Path "$BUILD_DIR\obj\MelodyMind_resource_res.o") {
        $objects += "$BUILD_DIR\obj\MelodyMind_resource_res.o"
    }
    
    & "$MINGW_PATH\bin\g++.exe" -mwindows "-Wl,-s" "-Wl,-subsystem,console" -mthreads `
        -o "$RELEASE_DIR\MelodyMind.exe" `
        $objects `
        -lwinmm `
        "$QT_PATH\lib\libQt5QuickControls2.a", "$QT_PATH\lib\libQt5Quick.a",
        "$QT_PATH\lib\libQt5MultimediaWidgets.a", "$QT_PATH\lib\libQt5Multimedia.a",
        "$QT_PATH\lib\libQt5Widgets.a", "$QT_PATH\lib\libQt5Gui.a",
        "$QT_PATH\lib\libQt5Qml.a", "$QT_PATH\lib\libQt5Network.a",
        "$QT_PATH\lib\libQt5Sql.a", "$QT_PATH\lib\libQt5Core.a" `
        2>&1 | Out-Null
    
    if ($LASTEXITCODE -ne 0) { throw "Linking failed" }
    
    $exeSize = [math]::Round((Get-Item "$RELEASE_DIR\MelodyMind.exe").Length / 1KB, 2)
    Write-Host "[OK] Created: $exeSize KB" -ForegroundColor Green
    
    # Step 7: Copy dependencies
    Write-Host "[7/7] Copying dependencies..." -ForegroundColor Yellow
    
    # Qt DLLs
    foreach ($dll in @("Qt5Core.dll","Qt5Gui.dll","Qt5Widgets.dll","Qt5Qml.dll",
                       "Qt5Quick.dll","Qt5QuickControls2.dll","Qt5Multimedia.dll",
                       "Qt5MultimediaWidgets.dll","Qt5Network.dll","Qt5Sql.dll","Qt5Svg.dll")) {
        Copy-Item "$QT_PATH\bin\$dll" $RELEASE_DIR -Force | Out-Null
    }
    
    # MinGW DLLs
    foreach ($dll in @("libgcc_s_seh-1.dll","libstdc++-6.dll","libwinpthread-1.dll","libssp-0.dll")) {
        Copy-Item "$MINGW_PATH\bin\$dll" $RELEASE_DIR -Force | Out-Null
    }
    
    # Plugins
    New-Item -ItemType Directory -Path "$RELEASE_DIR\platforms" -Force | Out-Null
    Copy-Item "$QT_PATH\plugins\platforms\qwindows.dll" "$RELEASE_DIR\platforms\" -Force | Out-Null
    
    New-Item -ItemType Directory -Path "$RELEASE_DIR\imageformats" -Force | Out-Null
    Get-ChildItem "$QT_PATH\plugins\imageformats\*.dll" | ForEach-Object {
        Copy-Item $_.FullName "$RELEASE_DIR\imageformats\" -Force | Out-Null
    }
    
    # QML modules
    New-Item -ItemType Directory -Path "$RELEASE_DIR\qml" -Force | Out-Null
    foreach ($mod in @("QtQuick","QtQuick.2","Qt")) {
        if (Test-Path "$QT_PATH\qml\$mod") {
            Copy-Item -Path "$QT_PATH\qml\$mod" -Destination "$RELEASE_DIR\qml\" -Recurse -Force | Out-Null
        }
    }
    
    Write-Host "[OK]" -ForegroundColor Green
    
    # Success!
    Write-Host ""
    Write-Host "============================================" -ForegroundColor Green
    Write-Host "  BUILD SUCCESSFUL!" -ForegroundColor Green
    Write-Host "============================================" -ForegroundColor Green
    Write-Host ""
    Write-Host "Output: $RELEASE_DIR\MelodyMind.exe" -ForegroundColor White
    Write-Host "Size: $exeSize KB" -ForegroundColor White
    Write-Host ""
    
    # Launch
    Set-Location $RELEASE_DIR
    Start-Process "MelodyMind.exe"
    Write-Host "Application launched!" -ForegroundColor Cyan
    
} catch {
    Write-Host ""
    Write-Host "============================================" -ForegroundColor Red
    Write-Host "  BUILD FAILED!" -ForegroundColor Red
    Write-Host "============================================" -ForegroundColor Red
    Write-Host "Error: $_" -ForegroundColor Red
    exit 1
}
