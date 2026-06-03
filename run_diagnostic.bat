@echo off
chcp 65001 >nul 2>&1
title MelodyMind - 启动器 v2.0

:: ============================================
::   MelodyMind 增强版启动脚本
::   特性: 完整诊断 + 错误处理 + 日志记录
:: ============================================

setlocal enabledelayedexpansion

:: 配置路径
set QT_DIR=D:\QTfile\5.12.11\mingw73_64\bin
set MINGW_DIR=D:\QTfile\Tools\mingw730_64\bin
set PROJECT_DIR=%~dp0
set EXE_PATH=%PROJECT_DIR%release\MelodyMind.exe
set LOG_FILE=%PROJECT_DIR%startup_log.txt

echo.
echo ╔══════════════════════════════════════╗
echo ║   🎵 MelodyMind 启动器 v2.0         ║
echo ║   增强诊断模式                      ║
echo ╚══════════════════════════════════════╝
echo.

:: 清空旧日志
echo MelodyMind 启动日志 > "%LOG_FILE%"
echo 生成时间: %date% %time% >> "%LOG_FILE%"
echo ======================================== >> "%LOG_FILE%"
echo. >> "%LOG_FILE%"

:: [步骤 1] 环境检查
echo [1/6] 检查环境...
echo [1/6] 检查环境... >> "%LOG_FILE%"

:: 检查可执行文件
if not exist "%EXE_PATH%" (
    echo    ❌ 错误: 未找到 MelodyMind.exe
    echo    ❌ 错误: 未找到 MelodyMind.exe >> "%LOG_FILE%"
    echo.
    echo 请先编译项目!
    echo    运行 dev.bat 选择 [3] 重新编译
    goto :error_exit
)
echo    ✅ MelodyMind.exe 存在
echo    ✅ MelodyMind.exe 存在 >> "%LOG_FILE%"

for %%A in ("%EXE_PATH%) do (
    echo       📄 文件大小: %%~zA bytes
    echo       📄 文件大小: %%~zA bytes >> "%LOG_FILE%"
    echo       🕐 修改时间: %%~tA
    echo       🕐 修改时间: %%~tA >> "%LOG_FILE%"
)

:: 检查 Qt 库
if not exist "%QT_DIR%\Qt5Widgets.dll" (
    echo    ❌ 错误: 未找到 Qt 库
    echo    ❌ 错误: 未找到 Qt 库 >> "%LOG_FILE%"
    echo.
    echo Qt 路径: %QT_DIR%
    goto :error_exit
)
echo    ✅ Qt5Widgets.dll 存在
echo    ✅ Qt5Widgets.dll 存在 >> "%LOG_FILE%"

:: [步骤 2] 设置环境变量
echo.
echo [2/6] 配置环境变量...
echo [2/6] 配置环境变量... >> "%LOG_FILE%"

set PATH=%QT_DIR%;%MINGW_DIR%;%PATH%
echo    ✅ PATH 已更新
echo    ✅ PATH 已更新 >> "%LOG_FILE%"
echo       %QT_DIR%
echo       %MINGW_DIR%

:: [步骤 3] 验证 DLL 可访问性
echo.
echo [3/6] 验证 DLL 加载...
echo [3/6] 验证 DLL 加载... >> "%LOG_FILE%"

where Qt5Core.dll >nul 2>&1
if errorlevel 1 (
    echo    ⚠️  警告: Qt5Core.dll 不在 PATH 中
    echo    ⚠️  警告: Qt5Core.dll 不在 PATH 中 >> "%LOG_FILE%"
) else (
    echo    ✅ Qt DLL 可访问
    echo    ✅ Qt DLL 可访问 >> "%LOG_FILE%"
)

:: [步骤 4] 创建日志目录
echo.
echo [4/6] 准备运行环境...
echo [4/6] 准备运行环境... >> "%LOG_FILE%"

:: 确保应用数据目录存在
if not exist "%APPDATA%\MelodyMind" (
    mkdir "%APPDATA%\MelodyMind"
    echo    ✅ 创建数据目录: %APPDATA%\MelodyMind
    echo    ✅ 创建数据目录 >> "%LOG_FILE%"
) else (
    echo    ✅ 数据目录已存在
)

:: [步骤 5] 启动应用
echo.
echo [5/6] 🚀 启动 MelodyMind...
echo [5/6] 启动 MelodyMind... >> "%LOG_FILE%"
echo.
echo ┌────────────────────────────────────┐
echo │  应用正在启动，请稍候...            │
echo │  如有 GUI 窗口弹出，请查看任务栏     │
echo └────────────────────────────────────┘
echo.
echo ================================================== >> "%LOG_FILE%"
echo 应用输出: >> "%LOG_FILE%"
echo ================================================== >> "%LOG_FILE%"

cd /d "%PROJECT_DIR%release"

:: 使用 call 直接运行（不使用 start），以便捕获所有输出
"%EXE_PATH%" >> "%LOG_FILE%" 2>&1
set EXIT_CODE=%errorlevel%

echo.
echo ================================================== >> "%LOG_FILE%"
echo 应用退出码: %EXIT_CODE% >> "%LOG_FILE%"
echo ================================================== >> "%LOG_FILE%"

:: [步骤 6] 结果报告
echo.
echo [6/6] 启动完成报告
echo [6/6] 启动完成报告 >> "%LOG_FILE%"

if %EXIT_CODE% equ 0 (
    echo    ✅ 应用正常退出 (代码: 0)
    echo    ✅ 应用正常退出 >> "%LOG_FILE%"
) else (
    echo    ⚠️  应用异常退出 (代码: %EXIT_CODE%)
    echo    ⚠️  应用异常退出 (代码: %EXIT_CODE%) >> "%LOG_FILE%"
)

echo.
echo ╔══════════════════════════════════════╗
echo ║                                      ║
echo ║   📋 详细日志已保存到:               ║
echo ║   %LOG_FILE%                    ║
echo ║                                      ║
echo ╚══════════════════════════════════════╝
echo.

:: 显示最后20行日志（关键信息）
echo === 最近的应用输出 ===
tail -n 20 "%LOG_FILE%" 2>nul || type "%LOG_FILE%" | more +0
echo.

pause
goto :eof

:error_exit
echo.
echo ╔══════════════════════════════════════╗
echo ║  ❌ 启动失败!                        ║
echo ║                                      ║
echo ║  请检查以下项目:                     ║
echo ║  1. 是否已编译项目?                   ║
echo ║  2. Qt 安装路径是否正确?              ║
echo ║  3. 文件是否被占用?                   ║
echo ║                                      ║
echo ║  建议: 运行 dev.bat 选择 [3] 重编译   ║
echo ╚══════════════════════════════════════╝
echo.
pause
exit /b 1

:eof
endlocal
