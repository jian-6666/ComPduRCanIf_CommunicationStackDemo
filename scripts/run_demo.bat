@echo off
REM =============================================================================
REM run_demo.bat — Build and run the ComPduRCanIf_CommunicationStackDemo
REM Usage: scripts\run_demo.bat [scenario]
REM   scenario: 1-5 (optional, default: run all)
REM =============================================================================

echo ============================================================
echo   ComPduRCanIf_CommunicationStackDemo -- Build and Run
echo ============================================================

cd /d "%~dp0\.."

echo [1/2] Building...
gcc -std=c11 -Wall -Wextra -Iinc -Iconfig -o ComPduRCanIf_Demo.exe ^
    src\Demo_Log.c src\Det.c src\CanIf.c src\PduR.c src\Com.c ^
    src\App.c src\Demo_Config.c src\main.c

if %ERRORLEVEL% NEQ 0 (
    echo Build FAILED.
    exit /b 1
)

echo [2/2] Running demo...
echo.

if "%1"=="" (
    ComPduRCanIf_Demo.exe
) else (
    ComPduRCanIf_Demo.exe %1
)
