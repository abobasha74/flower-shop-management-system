@echo off
chcp 65001 >nul
setlocal EnableDelayedExpansion

echo ============================================================
echo   نظام إدارة محل الزهور - البناء والتشغيل على ويندوز
echo ============================================================

set "ROOT_DIR=%~dp0.."
cd /d "%ROOT_DIR%"

REM Locate Qt 6 installation if QT6_DIR is not already set
if "%QT6_DIR%"=="" (
    for /d %%D in ("C:\Qt\6.*\msvc2022_64") do set "QT6_DIR=%%~fD"
)
if "%QT6_DIR%"=="" (
    for /d %%D in ("C:\Qt\6.*\mingw_64") do set "QT6_DIR=%%~fD"
)

if "%QT6_DIR%"=="" (
    echo [خطأ] لم يتم العثور على Qt 6 في C:\Qt.
    echo يرجى تعيين المتغير QT6_DIR إلى مسار Qt6 مثل: set QT6_DIR=C:\Qt\6.8.3\msvc2022_64
    pause
    exit /b 1
)

echo [1/4] تم العثور على Qt 6 في: %QT6_DIR%

set "BUILD_DIR=build"
set "APP_OUTPUT_DIR=%CD%\build\Release"

REM Locate CMake (system PATH or VS 2022 bundled CMake)
where cmake >nul 2>&1
if errorlevel 1 (
    set "VS_CMAKE=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin"
    if exist "!VS_CMAKE!\cmake.exe" (
        set "PATH=!VS_CMAKE!;%PATH%"
    )
)

echo [2/4] تهيئة مشروع CMake...
cmake -S . -B "%BUILD_DIR%" -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="%QT6_DIR%" -DCMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE="%APP_OUTPUT_DIR%"
if errorlevel 1 (
    echo [خطأ] فشلت تهيئة CMake.
    pause
    exit /b 1
)

echo [3/4] ترجمة التطبيق والاختبارات...
cmake --build "%BUILD_DIR%" --config Release --parallel
if errorlevel 1 (
    echo [خطأ] فشل البناء البرمجي.
    pause
    exit /b 1
)

set "EXE_PATH=%APP_OUTPUT_DIR%\FlowerShopSystem.exe"

if exist "%QT6_DIR%\bin\windeployqt.exe" (
    echo [4/4] تجهيز ملفات Qt التشغيلية...
    "%QT6_DIR%\bin\windeployqt.exe" --release --no-translations "%EXE_PATH%" >nul
)

echo تشغيل التطبيق الآن...
start "" "%EXE_PATH%"
endlocal
