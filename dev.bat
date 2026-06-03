@echo off
chcp 65001 >nul 2>&1
title MelodyMind - Developer Tools

:: ============================================
::   MelodyMind 开发者工具脚本
::   功能: 编译 / 运行 / 清理 / 完整测试
:: ============================================

set QT_DIR=D:\QTfile\5.12.11\mingw73_64\bin
set QMAKE=%QT_DIR%\qmake.exe
set MINGW_DIR=D:\QTfile\Tools\mingw730_64\bin
set MAKE=%MINGW_DIR%\mingw32-make.exe
set PROJECT_DIR=%~dp0

:menu
cls
echo ╔══════════════════════════════════════╗
echo ║     🎵 MelodyMind 开发者工具         ║
echo ╠══════════════════════════════════════╣
echo ║                                      ║
echo ║   [1] 🚀 启动应用 (Run)             ║
echo ║   [2] 🔨 编译项目 (Build)            ║
echo ║   [3] 🔧 清理并重新编译 (Rebuild)    ║
echo ║   [4] 🧪 完整测试流程 (Full Test)    ║
echo ║   [5] 🗑️  清理构建文件 (Clean)       ║
echo ║   [6] 📊 查看项目信息 (Info)         ║
echo ║                                      ║
echo ║   [0] ❌ 退出                        ║
echo ╚══════════════════════════════════════╝
echo.
set /p choice=请选择操作 (0-6): 

if "%choice%"=="1" goto run
if "%choice%"=="2" goto build
if "%choice%"=="3" goto rebuild
if "%choice%"=="4" goto fulltest
if "%choice%"=="5" goto clean
if "%choice%"=="6" goto info
if "%choice%"=="0" goto end

echo ⚠️  无效选择，请重新输入
timeout /t 2 >nul
goto menu

:run
echo.
echo ========================================
echo   🚀 正在启动 MelodyMind...
echo ========================================
call :setup_env
if errorlevel 1 (
    pause
    goto menu
)

if not exist "%PROJECT_DIR%release\MelodyMind.exe" (
    echo ❌ 错误: 未找到可执行文件
    echo 请先编译项目 (选择选项 2 或 3)
    pause
    goto menu
)

start "" "%PROJECT_DIR%release\MelodyMind.exe"
echo ✅ 应用已启动!
echo.
pause
goto menu

:build
echo.
echo ========================================
echo   🔨 正在编译项目...
echo ========================================
call :setup_env
if errorlevel 1 (
    pause
    goto menu
)

cd /d "%PROJECT_DIR%"
"%QMAKE%" MelodyMind.pro
if errorlevel 1 (
    echo ❌ qmake 执行失败
    pause
    goto menu
)

"%MAKE%" -j4
if errorlevel 1 (
    echo ❌ 编译失败!
    pause
    goto menu
)

echo.
echo ✅ 编译成功!
echo 📁 可执行文件: %PROJECT_DIR%release\MelodyMind.exe
call :show_exe_info
pause
goto menu

:rebuild
echo.
echo ========================================
echo   🔧 正在清理并重新编译...
echo ========================================
call :setup_env
if errorlevel 1 (
    pause
    goto menu
)

cd /d "%PROJECT_DIR%"
"%MAKE%" clean 2>nul
echo ✅ 清理完成

"%QMAKE%" MelodyMind.pro
if errorlevel 1 (
    echo ❌ qmake 执行失败
    pause
    goto menu
)

"%MAKE%" -j4
if errorlevel 1 (
    echo ❌ 编译失败!
    pause
    goto menu
)

echo.
echo ✅ 重新编译成功!
call :show_exe_info
pause
goto menu

:fulltest
echo.
echo ========================================
echo   🧪 执行完整测试流程...
echo ========================================
echo.

echo [步骤 1/3] 清理旧构建...
call :setup_env
if errorlevel 1 (
    pause
    goto menu
)
cd /d "%PROJECT_DIR%"
"%MAKE%" clean 2>nul
echo ✅ 完成

echo.
echo [步骤 2/3] 编译项目...
"%QMAKE%" MelodyMind.pro
if errorlevel 1 (
    echo ❌ qmake 失败
    pause
    goto menu
)
"%MAKE%" -j4
if errorlevel 1 (
    echo ❌ 编译失败
    pause
    goto menu
)
echo ✅ 编译成功

echo.
echo [步骤 3/3] 启动应用测试...
start /wait "" "%PROJECT_DIR%release\MelodyMind.exe"
echo ✅ 应用已关闭

echo.
echo ========================================
echo   🎉 测试流程完成!
echo ========================================
call :show_exe_info
pause
goto menu

:clean
echo.
echo ========================================
echo   🗑️  正在清理构建文件...
echo ========================================
cd /d "%PROJECT_DIR%"
"%MAKE%" clean 2>nul
echo ✅ 清理完成!
echo.
pause
goto menu

:info
echo.
echo ========================================
echo   📊 项目信息
echo ========================================
echo.
echo 📁 项目目录:
echo   %PROJECT_DIR%
echo.
echo 📦 Qt 版本:
echo   D:\QTfile\5.12.11\mingw73_64
echo.
echo 🔧 编译器:
echo   MinGW 7.3.0 64-bit
echo   D:\QTfile\Tools\mingw730_64
echo.
call :show_exe_info
echo.
echo 📂 源代码统计:
for /r "%PROJECT_DIR%src" %%f in (*.cpp *.h) do set /a files+=1
echo   源文件数量: %files%
set files=0
echo.
pause
goto menu

:end
echo.
echo 👋 感谢使用 MelodyMind! 再见!
exit /b 0

:: ============================================
::   函数定义
:: ============================================

:setup_env
:: 设置环境变量
set PATH=%QT_DIR%;%MINGW_DIR%;%PATH%

:: 检查 Qt 是否存在
if not exist "%QT_DIR%\Qt5Widgets.dll" (
    echo ❌ 错误: 未找到 Qt 库文件
    echo 请确认路径: %QT_DIR%
    exit /b 1
)
exit /b 0

:show_exe_info
if exist "%PROJECT_DIR%release\MelodyMind.exe" (
    echo.
    echo 📄 可执行文件信息:
    for %%A in ("%PROJECT_DIR%release\MelodyMind.exe") do (
        echo   文件大小: %%~zA bytes
        echo   修改时间: %%~tA
    )
)
exit /b 0
