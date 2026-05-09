@echo off
setlocal enabledelayedexpansion

set "APP_NAME=SwordfishEngine"
set "LOG_WINDOW_TITLE=%APP_NAME% Build"
set "SIGNAL_FILE_PATH=%TEMP%\%APP_NAME%_rebuild.tmp"

if "%1"=="LOOP" goto :WORKER_INITIALIZE

tasklist /fi "WINDOWTITLE eq %LOG_WINDOW_TITLE%" | find "cmd.exe" >nul
if %ERRORLEVEL% equ 0 (
    echo [SIGNAL] Triggering rebuild in existing window...
    echo. > "%SIGNAL_FILE_PATH%"
    exit /b 0
) else (
    echo [LAUNCH] Starting persistent worker window...
    echo. > "%SIGNAL_FILE_PATH%"
    start "" /D "%~dp0" cmd /c "title %LOG_WINDOW_TITLE% && "%~f0" LOOP"
    exit /b 0
)

:WORKER_INITIALIZE
title %LOG_WINDOW_TITLE%
if not defined VCINSTALLDIR (
    echo [SYSTEM] Initializing MSVC Environment...
    call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
)

:IDLE_LOOP
if not exist "%SIGNAL_FILE_PATH%" (
    ping 1.0.0.0 -n 1 -w 100 >nul
    goto :IDLE_LOOP
)
else goto :BUILD_PROCESS

:BUILD_PROCESS
cls
if exist "%SIGNAL_FILE_PATH%" del "%SIGNAL_FILE_PATH%"   

:: bring build console window to front
powershell -ExecutionPolicy Bypass -Command ^
    "$title = '%LOG_WINDOW_TITLE%';" ^
    "Add-Type -TypeDefinition 'using System; using System.Runtime.InteropServices; public class WinUtil { [DllImport(\"user32.dll\")] public static extern bool SetForegroundWindow(IntPtr hWnd); [DllImport(\"user32.dll\")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow); }';" ^
    "$p = Get-Process 'cmd' -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowTitle -eq $title };" ^
    "if ($p) { [void][WinUtil]::ShowWindow($p[0].MainWindowHandle, 5); [void][WinUtil]::SetForegroundWindow($p[0].MainWindowHandle); }"      

echo --- UPDATING CMAKELISTS.TXT ---
powershell -ExecutionPolicy Bypass -Command ^
    "$cmakePath = 'CMakeLists.txt';" ^
    "$root = (Get-Item .).FullName + '\';" ^
    "$files = Get-ChildItem -Path src -File -Recurse | Where-Object { $_.Extension -match '^\.(cpp|c|h|hpp)$' };" ^
    "$srcFilesList = $files | ForEach-Object { '    \"${CMAKE_CURRENT_SOURCE_DIR}/' + $_.FullName.Replace($root, '').Replace('\', '/') + '\"' } | Sort-Object;" ^
    "$newSrcFiles = 'set(SRC_FILES' + [Environment]::NewLine + ($srcFilesList -join [Environment]::NewLine) + [Environment]::NewLine + ')';" ^
    "$content = Get-Content $cmakePath -Raw;" ^
    "$content = [Regex]::Replace($content, 'set\(SRC_FILES\s*.*?\)', $newSrcFiles, [System.Text.RegularExpressions.RegexOptions]::Singleline);" ^
    "Set-Content -Path $cmakePath -Value $content -NoNewline;" ^
    "Write-Host 'CMakeLists.txt updated successfully.'"

echo --- STARTING BUILD ---
if not exist build mkdir build

cmake -G Ninja -S . -B build ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_MAKE_PROGRAM="%CD%\ninja.exe" ^
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
if %ERRORLEVEL% neq 0 goto :IDLE_LOOP

cmake --build build 
if %ERRORLEVEL% neq 0 goto :IDLE_LOOP

echo --- BUILD SUCCESSFUL ---

goto :IDLE_LOOP