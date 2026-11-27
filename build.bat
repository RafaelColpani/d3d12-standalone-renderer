@echo off
setlocal EnableExtensions

REM Always run from the repository root (the folder containing this .bat).
pushd "%~dp0" >nul

set "BUILD_DIR=build"
set "CONFIG=Debug"
set "TARGET=Renderer"
set "ACTION=%~1"

if "%ACTION%"=="" set "ACTION=all"

if /I "%ACTION%"=="all" goto all
if /I "%ACTION%"=="configure" goto configure
if /I "%ACTION%"=="build" goto build
if /I "%ACTION%"=="run" goto run
if /I "%ACTION%"=="clean" goto clean
if /I "%ACTION%"=="rebuild" goto rebuild

goto usage

:all
call :configure_project
if errorlevel 1 goto failure
call :build_project
if errorlevel 1 goto failure
call :run_project
if errorlevel 1 goto failure
goto success

:configure
call :configure_project
if errorlevel 1 goto failure
goto success

:build
call :build_project
if errorlevel 1 goto failure
goto success

:run
call :run_project
if errorlevel 1 goto failure
goto success

:clean
call :clean_project
if errorlevel 1 goto failure
goto success

:rebuild
call :clean_project
if errorlevel 1 goto failure
call :configure_project
if errorlevel 1 goto failure
call :build_project
if errorlevel 1 goto failure
goto success

:configure_project
echo.
echo [CMake] Configuring project...
if not exist "CMakeLists.txt" (
    echo [ERROR] CMakeLists.txt was not found. Run this script from the repository root.
    exit /b 1
)

REM Reuse the generator already stored in CMakeCache.txt when a build folder exists.
if exist "%BUILD_DIR%\CMakeCache.txt" (
    cmake -S . -B "%BUILD_DIR%"
) else (
    cmake -S . -B "%BUILD_DIR%" -A x64
)
if errorlevel 1 exit /b 1
exit /b 0

:build_project
if not exist "%BUILD_DIR%\CMakeCache.txt" (
    call :configure_project
    if errorlevel 1 exit /b 1
)

echo.
echo [CMake] Building %TARGET% (%CONFIG%)...
cmake --build "%BUILD_DIR%" --config "%CONFIG%"
if errorlevel 1 exit /b 1
exit /b 0

:run_project
set "EXE_PATH="
if exist "%BUILD_DIR%\%CONFIG%\%TARGET%.exe" set "EXE_PATH=%BUILD_DIR%\%CONFIG%\%TARGET%.exe"
if not defined EXE_PATH if exist "%BUILD_DIR%\%TARGET%.exe" set "EXE_PATH=%BUILD_DIR%\%TARGET%.exe"

if not defined EXE_PATH (
    echo [ERROR] %TARGET%.exe was not found. Run: build.bat build