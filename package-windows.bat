@echo off
setlocal EnableExtensions

where cmake >nul 2>nul || (
    echo ERROR: cmake was not found in PATH.
    exit /b 1
)
where cpack >nul 2>nul || (
    echo ERROR: cpack was not found in PATH.
    exit /b 1
)
where windeployqt >nul 2>nul || (
    echo ERROR: windeployqt was not found in PATH.
    exit /b 1
)

where makensis >nul 2>nul
if errorlevel 1 if exist "%ProgramFiles(x86)%\NSIS\makensis.exe" (
    set "PATH=%ProgramFiles(x86)%\NSIS;%PATH%"
)

set "ROOT=%~dp0"
set "BUILD_DIR=%ROOT%build"

if not exist "%BUILD_DIR%\CMakeCache.txt" (
    call "%ROOT%configure.bat"
    if errorlevel 1 exit /b %errorlevel%
)

cmake --build "%BUILD_DIR%" --config Release --parallel
if errorlevel 1 exit /b %errorlevel%

pushd "%BUILD_DIR%"
cpack --config CPackConfig.cmake -G ZIP
if errorlevel 1 (
    popd
    exit /b %errorlevel%
)

where makensis >nul 2>nul
if not errorlevel 1 (
    cpack --config CPackConfig.cmake -G NSIS
    if errorlevel 1 (
        popd
        exit /b %errorlevel%
    )
) else (
    echo INFO: makensis was not found; ZIP package was created, NSIS installer skipped.
)
popd

echo Packaging completed successfully.
endlocal
