@echo off
chcp 65001 >nul
setlocal
set "ROOT_DIR=%~dp0.."
cd /d "%ROOT_DIR%"

set "QT6_DIR=%QT6_DIR%"
if "%QT6_DIR%"=="" set "QT6_DIR=C:\Qt\6.8.3\msvc2022_64"

cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="%QT6_DIR%" -DCMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE="%CD%\build\Release"
if errorlevel 1 exit /b 1
cmake --build build --config Release --parallel
if errorlevel 1 exit /b 1
"%QT6_DIR%\bin\windeployqt.exe" --release --no-translations "%CD%\build\Release\FlowerShopSystem.exe"
if not exist customer-deployment mkdir customer-deployment
robocopy "%CD%\build\Release" "%CD%\customer-deployment" /E /XF "*Tests.exe" "*.pdb" "Qt6Test.dll" "FlowerShopCore.lib" "test-output.txt"
echo Customer deployment is ready at: %CD%\customer-deployment
endlocal
