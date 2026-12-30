@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "pocketf4_script=%~dp0PocketF4.ps1"

:menu
echo.
echo PocketF4
echo   1  Check computer and USB devices
echo   2  Flash board check
echo   3  Flash LCD check
echo   4  Flash Snake
echo   5  Open serial monitor
echo   6  Build board check
echo   7  Build LCD check
echo   8  Build Snake
echo   Q  Quit
choice /c 12345678Q /n /m "Select: "
if errorlevel 255 exit /b 1
if errorlevel 9 exit /b 0
if errorlevel 8 goto build_snake
if errorlevel 7 goto build_lcd
if errorlevel 6 goto build_board
if errorlevel 5 goto monitor
if errorlevel 4 goto flash_snake
if errorlevel 3 goto flash_lcd
if errorlevel 2 goto flash_board
if errorlevel 1 goto check
exit /b 1

:check
call :run -Action Check
goto wait

:flash_board
call :run -Action Flash -Stage board
goto wait

:flash_lcd
call :run -Action Flash -Stage lcd
goto wait

:flash_snake
call :run -Action Flash -Stage snake
goto wait

:monitor
call :run -Action Monitor -PromptForPort
goto wait

:build_board
call :run -Action Build -Stage board
goto wait

:build_lcd
call :run -Action Build -Stage lcd
goto wait

:build_snake
call :run -Action Build -Stage snake
goto wait

:wait
if errorlevel 1 echo.
if errorlevel 1 echo The action returned an error. See the output above.
echo.
pause
goto menu

:run
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%pocketf4_script%" %*
exit /b %errorlevel%
