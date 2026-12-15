@echo off
chcp 65001 >nul
setlocal EnableDelayedExpansion

set "PROJECT_DIR=%~dp0"
if "!PROJECT_DIR:~-1!"=="\" set "PROJECT_DIR=!PROJECT_DIR:~0,-1!"
cd /d "!PROJECT_DIR!"
if errorlevel 1 (
    echo [ERROR] Could not change directory to "!PROJECT_DIR!".
    pause
    exit /b 1
)

set "EXE_PATH=!PROJECT_DIR!\build\Release\FlowerShopSystem.exe"
set "APP_DIR=!PROJECT_DIR!\build\Release"

if not exist "!EXE_PATH!" (
    if exist "!PROJECT_DIR!\build_release_current\Release\FlowerShopSystem.exe" (
        set "EXE_PATH=!PROJECT_DIR!\build_release_current\Release\FlowerShopSystem.exe"
        set "APP_DIR=!PROJECT_DIR!\build_release_current\Release"
    )
)

if not exist "!EXE_PATH!" (
    echo ============================================================
    echo [ERROR] FlowerShopSystem.exe not found:
    echo   "!PROJECT_DIR!\build\Release\FlowerShopSystem.exe"
    echo.
    echo Please build the project first using:
    echo   scripts\build_and_run.bat
    echo ============================================================
    pause
    exit /b 1
)

set "PATH=!APP_DIR!;!PATH!"
if exist "C:\Qt\6.8.3\msvc2022_64\bin" set "PATH=C:\Qt\6.8.3\msvc2022_64\bin;!PATH!"

if not exist "!APP_DIR!\Qt6Core.dll" if not exist "C:\Qt\6.8.3\msvc2022_64\bin\Qt6Core.dll" (
    echo [ERROR] Qt 6 runtime DLLs were not found in APP_DIR or C:\Qt\6.8.3\msvc2022_64\bin.
    echo Please run windeployqt.exe on "!EXE_PATH!" first.
    pause
    exit /b 1
)

pushd "!APP_DIR!"
"!EXE_PATH!"
set "APP_EXIT=!ERRORLEVEL!"
popd

if not "!APP_EXIT!"=="0" (
    echo.
    echo [ERROR] Application exited with error code: !APP_EXIT!
    pause
    exit /b !APP_EXIT!
)

endlocal
