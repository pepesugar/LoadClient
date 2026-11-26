@echo off
setlocal EnableExtensions

where cmake >nul 2>nul || (
    echo ERROR: cmake was not found in PATH.
    exit /b 1
)
where g++ >nul 2>nul || (
    echo ERROR: g++ was not found in PATH. Start an MSYS2 MinGW shell or add it to PATH.
    exit /b 1
)
where qmake6 >nul 2>nul || (
    echo ERROR: qmake6 was not found in PATH. Install the Qt6 MinGW package in MSYS2.
    exit /b 1
)

for /f "delims=" %%Q in ('qmake6 -query QT_INSTALL_PREFIX') do set "QT_PREFIX=%%Q"
for /f "delims=" %%Q in ('qmake6 -query QT_INSTALL_PLUGINS') do set "QT_PLUGINS=%%Q"
if not defined QT_PREFIX (
    echo ERROR: Could not determine the Qt installation prefix.
    exit /b 1
)

if not exist "%QT_PREFIX%\lib\cmake\Qt6\Qt6Config.cmake" (
    echo ERROR: Qt6 CMake package was not found under "%QT_PREFIX%".
    exit /b 1
)
if not defined QT_PLUGINS (
    echo ERROR: Could not determine the Qt plugins directory.
    exit /b 1
)
if not exist "%QT_PLUGINS%\sqldrivers\qsqlite.dll" (
    echo ERROR: Qt SQLite driver was not found under "%QT_PLUGINS%\sqldrivers".
    exit /b 1
)

set "BUILD_DIR=%~dp0build"
cmake -S "%~dp0." -B "%BUILD_DIR%" -G "MinGW Makefiles" ^
    -DCMAKE_CXX_COMPILER=g++ ^
    -DCMAKE_C_COMPILER=gcc ^
    -DCMAKE_PREFIX_PATH="%QT_PREFIX%"
if errorlevel 1 exit /b %errorlevel%

cmake --build "%BUILD_DIR%" --config Release --parallel
if errorlevel 1 exit /b %errorlevel%

echo Build completed successfully.
endlocal
