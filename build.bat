@echo off
setlocal enabledelayedexpansion

:: --- CONFIGURATION ---
set "APP_NAME=VulkanEngine"
set "LOG_WINDOW_TITLE=%APP_NAME% Logs"
set "SIGNAL_FILE_PATH=%TEMP%\%APP_NAME%_rebuild.tmp"
:: ---------------------

:: --- ENTRY POINT ---
:: This section determines the role of the current process. 
:: If the bat was run with args "LOOP", then skip ahead 
if "%1"=="LOOP" goto :WORKER_INITIALIZE


:: If a worker window already exists, then create a temp "SIGNAL" file and exit  
:: This will trigger a build in the worker window
:: Else, re-run this bat with args "LOOP"
tasklist /fi "WINDOWTITLE eq %LOG_WINDOW_TITLE%" | find "cmd.exe" >nul
if %ERRORLEVEL% equ 0 (
    echo [SIGNAL] Triggering rebuild in existing window...
    echo. > "%SIGNAL_FILE_PATH%"
    exit /b 0
) else (
    echo [LAUNCH] Starting persistent worker window...
    echo. > "%SIGNAL_FILE_PATH%"
    start "" cmd /c "title %LOG_WINDOW_TITLE% && "%~f0" LOOP"
    exit /b 0
)

:: --- WORKER SETUP ---
:: Only reached by the process started with "LOOP" 
:: Set up msvc environment and set console window title
:WORKER_INITIALIZE
title %LOG_WINDOW_TITLE%
if not defined VCINSTALLDIR (
    echo [SYSTEM] Initializing MSVC Environment...
    call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
)

:: --- IDLE WAIT LOOP ---  
:: Wait for the temp "SIGNAL" file to appear using 100ms ping trick
:IDLE_LOOP
if not exist "%SIGNAL_FILE_PATH%" (
    ping 1.0.0.0 -n 1 -w 100 >nul
    goto :IDLE_LOOP
)
else goto :BUILD_PROCESS


:: --- ACTUAL BUILD PROCESS ---
:BUILD_PROCESS
cls 

:: Delete the "SIGNAL" file and close previous instance of app
if exist "%SIGNAL_FILE_PATH%" del "%SIGNAL_FILE_PATH%"

echo [SYSTEM] Terminating existing instance...
:: Kill by name and force it. We use the filename without extension for Get-Process.
powershell -Command "Stop-Process -Name '%APP_NAME%' -Force -ErrorAction SilentlyContinue"

:: Fallback: specifically kill the task by image name
taskkill /f /im "%APP_NAME%.exe" /t >nul 2>&1

:: Verify the file is no longer locked before proceeding
:WAIT_FOR_LOCK
2>nul ( >>"..\%APP_NAME%.exe" (call ))
if %ERRORLEVEL% neq 0 (
    echo [WAIT] Waiting for %APP_NAME%.exe to exit...
    ping 1.0.0.0 -n 1 -w 200 >nul
    goto :WAIT_FOR_LOCK
)

echo --- UPDATING CMAKELISTS.TXT ---
:: PowerShell script to update SRC_FILES and SRC_FOLDERS with escaped characters
powershell -ExecutionPolicy Bypass -Command ^
    "$cmakePath = 'CMakeLists.txt';" ^
    "$root = (Get-Item .).FullName + '\';" ^
    "$files = Get-ChildItem -Path src -File -Recurse | Where-Object { $_.Extension -match '^\.(cpp|c|h|hpp)$' };" ^
    "$srcFilesList = $files | ForEach-Object { '    \"${CMAKE_CURRENT_SOURCE_DIR}/' + $_.FullName.Replace($root, '').Replace('\', '/') + '\"' } | Sort-Object;" ^
    "$srcFoldersList = $files | ForEach-Object { '    \"${CMAKE_CURRENT_SOURCE_DIR}/' + $_.DirectoryName.Replace($root, '').Replace('\', '/') + '\"' } | Select-Object -Unique | Sort-Object;" ^
    "$newSrcFiles = 'set(SRC_FILES' + [Environment]::NewLine + ($srcFilesList -join [Environment]::NewLine) + [Environment]::NewLine + ')';" ^
    "$newSrcFolders = 'set(SRC_FOLDERS' + [Environment]::NewLine + ($srcFoldersList -join [Environment]::NewLine) + [Environment]::NewLine + ')';" ^
    "$content = Get-Content $cmakePath -Raw;" ^
    "$content = [Regex]::Replace($content, 'set\(SRC_FILES\s*.*?\)', $newSrcFiles, [System.Text.RegularExpressions.RegexOptions]::Singleline);" ^
    "$content = [Regex]::Replace($content, 'set\(SRC_FOLDERS\s*.*?\)', $newSrcFolders, [System.Text.RegularExpressions.RegexOptions]::Singleline);" ^
    "Set-Content -Path $cmakePath -Value $content -NoNewline;" ^
    "Write-Host 'CMakeLists.txt updated successfully.'"  
    
echo --- STARTING BUILD --- 

:: Create Directories
if not exist build mkdir build
if not exist shaders mkdir shaders
if not exist ui mkdir ui

:: Configure and Build (if build fails, wait until next signal for rebuild)
:: cmake will install the final exe and required files/folders in the 'app' folder 
cmake -G Ninja -S . -B build ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_MAKE_PROGRAM="%CD%\ninja.exe" ^
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
if %ERRORLEVEL% neq 0 goto :IDLE_LOOP

cmake --build build
if %ERRORLEVEL% neq 0 goto :IDLE_LOOP

echo --- BUILD SUCCESSFUL: RUNNING %APP_NAME% ---   

:: Start the app in the background while keeping output in the current console
start /b "" /d ".." "..\%APP_NAME%.exe"

:: Focus Logic with scroll lock Key bypass to activate window
powershell -ExecutionPolicy Bypass -Command ^
    "$code = 'using System; using System.Runtime.InteropServices; public class Util { ' + " ^
    "  '[DllImport(\"user32.dll\")] public static extern bool SetForegroundWindow(IntPtr hWnd);' + " ^
    "  '[DllImport(\"user32.dll\")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);' + " ^
    "  '[DllImport(\"user32.dll\")] public static extern bool IsIconic(IntPtr hWnd); }';" ^
    "Add-Type -TypeDefinition $code;" ^
    "$wshell = New-Object -ComObject WScript.Shell;" ^
    "$h = [IntPtr]::Zero; $attempts = 0;" ^
    "while ($h -eq [IntPtr]::Zero -and $attempts -lt 100) { " ^
    "  $p = Get-Process -Name '%APP_NAME%' -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowHandle -ne [IntPtr]::Zero }; " ^
    "  if ($p) { $h = $p[0].MainWindowHandle; } else { Start-Sleep -Milliseconds 100; $attempts++; } " ^
    "}; " ^
    "if ($h -ne [IntPtr]::Zero) { " ^
    "  $wshell.SendKeys('{SCROLLLOCK}'); " ^
    "  $wshell.SendKeys('{SCROLLLOCK}'); " ^
    "  [void][Util]::ShowWindow($h, 5); " ^
    "  [void][Util]::SetForegroundWindow($h); " ^
    "}"

goto :IDLE_LOOP