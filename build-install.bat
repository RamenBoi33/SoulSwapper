@echo off
rem Builds the mod from src\, runs its tests, and installs modelswap.asi into the game's plugins folder.
rem
rem   build-install.bat              build, test, install
rem   build-install.bat notest       build and install, tests skipped
rem   build-install.bat noinstall    build and test only
rem   build-install.bat nopause      do not wait for a key at the end
rem
rem The game must be closed to install. The file that is replaced is kept in release\my-builds\.
rem On a first install the defaults\ folder is copied to plugins\modelswap\; data that is already there is left alone.
rem The plugins folder is taken to be ..\plugins (this folder sits in the game's folder).
rem Another one: set MODELSWAP_PLUGINS=D:\somewhere\plugins before running.
setlocal
set "HERE=%~dp0"
if "%HERE:~-1%"=="\" set "HERE=%HERE:~0,-1%"
set "OUT=%HERE%\build"
set "CMAKE=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not defined MODELSWAP_PLUGINS for %%I in ("%HERE%\..\plugins") do set "MODELSWAP_PLUGINS=%%~fI"
set "PLUGINS=%MODELSWAP_PLUGINS%"
set "TESTS=1"
set "INSTALL=1"
set "WAIT=1"
set "RESULT=1"

:args
if "%~1"=="" goto start
if /i "%~1"=="notest" set "TESTS=0"
if /i "%~1"=="noinstall" set "INSTALL=0"
if /i "%~1"=="nopause" set "WAIT=0"
shift
goto args

:start
if not exist "%CMAKE%" where cmake >nul 2>nul && set "CMAKE=cmake"
if /i not "%CMAKE%"=="cmake" if not exist "%CMAKE%" goto no_cmake
cd /d "%HERE%"

echo === Building
if not exist "%OUT%\CMakeCache.txt" "%CMAKE%" -S "%HERE%" -B "%OUT%" -G "Visual Studio 17 2022" -A x64 -T v143,version=14.44 >nul
if not exist "%OUT%\CMakeCache.txt" goto configure_failed
rem old results must never pass for new ones
del /q "%OUT%\Release\modelswap.asi" "%OUT%\Release\rule_test.exe" "%OUT%\Release\hook_test.exe" "%OUT%\Release\menu_test.exe" 2>nul
"%CMAKE%" --build "%OUT%" --config Release > "%OUT%\build.log" 2>&1
if errorlevel 1 goto build_failed
if not exist "%OUT%\Release\modelswap.asi" goto build_failed
echo     built: %OUT%\Release\modelswap.asi
rem a build folder under C:\Users\(you) can put your Windows account name into the file: fine to use, not to hand out
findstr /i /m /c:"%USERNAME%" "%OUT%\Release\modelswap.asi" >nul 2>nul
if not errorlevel 1 echo     NOTE: this modelswap.asi contains your Windows account name (%USERNAME%). Do not publish this build.

if "%TESTS%"=="0" goto install
echo === Testing
set "BAD=0"
"%OUT%\Release\rule_test.exe" tests/data/donor.txt tests/outfits.txt tests/data/remembered.txt > "%OUT%\rule_test.out" 2>&1
if errorlevel 1 set "BAD=1"
findstr /c:"checks," /c:"FAILED" "%OUT%\rule_test.out"
"%OUT%\Release\hook_test.exe" "%OUT%\Release\modelswap.asi" tests\data > "%OUT%\hook_test.out" 2>&1
if errorlevel 1 set "BAD=1"
findstr /c:"checks," /c:"FAILED" "%OUT%\hook_test.out"
"%OUT%\Release\menu_test.exe" "%OUT%" tests\data > "%OUT%\menu_test.out" 2>&1
if errorlevel 1 set "BAD=1"
findstr /c:"checks," /c:"FAILED" "%OUT%\menu_test.out"
if "%BAD%"=="0" goto install
echo.
echo     Some tests FAILED (the lines above say which). A test checks what the mod did before your change,
echo     so a failure can be your change working as you meant it, or something else it broke.
if "%INSTALL%"=="0" goto done
choice /c YN /n /m "    Install anyway? [Y/N] "
if errorlevel 2 goto done

:install
if "%INSTALL%"=="0" goto ok
echo === Installing
tasklist /fi "imagename eq vodka.exe" 2>nul | find /i "vodka.exe" >nul
if not errorlevel 1 goto game_running
if not exist "%PLUGINS%\" goto no_plugins
rem where it goes: the plugins folder, or .disabled when Modmee is the one that is on
set "TARGET=%PLUGINS%\modelswap.asi"
if not exist "%TARGET%" if exist "%PLUGINS%\.disabled\modelswap.asi" set "TARGET=%PLUGINS%\.disabled\modelswap.asi"
for /f %%i in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd-HHmmss"') do set "STAMP=%%i"
if not exist "%TARGET%" goto copy_new
if not exist "%HERE%\release\my-builds\" mkdir "%HERE%\release\my-builds"
copy /y "%TARGET%" "%HERE%\release\my-builds\replaced-%STAMP%.asi" >nul
if errorlevel 1 goto backup_failed
echo     kept the old one: release\my-builds\replaced-%STAMP%.asi
:copy_new
copy /y "%OUT%\Release\modelswap.asi" "%TARGET%" >nul
if errorlevel 1 goto copy_failed
echo     installed: %TARGET%
if /i not "%TARGET%"=="%PLUGINS%\modelswap.asi" echo     NOTE: the mod is switched OFF (Modmee is on). switch.ps1 modelswap turns it on.
rem a first install: the women, bikinis and eye colours that come with the mod. Data that is already there is never touched.
if exist "%PLUGINS%\modelswap\" goto ok
xcopy /e /i /q /y "%HERE%\defaults" "%PLUGINS%\modelswap" >nul
if errorlevel 1 (echo     NOTE: the defaults could not be copied to %PLUGINS%\modelswap. Copy the defaults folder there by hand.) else echo     first install: defaults copied to %PLUGINS%\modelswap
goto ok

:ok
set "RESULT=0"
echo === Done
goto done

:no_cmake
echo Visual Studio 2022's cmake was not found:
echo   %CMAKE%
goto done
:configure_failed
echo The project could not be set up. Run this to see why:
echo   "%CMAKE%" -S "%HERE%" -B "%OUT%" -G "Visual Studio 17 2022" -A x64
goto done
:build_failed
echo The build FAILED. Nothing was installed. The errors:
findstr /c:"error" "%OUT%\build.log"
echo (all of it: %OUT%\build.log)
goto done
:game_running
echo The game is running. Close it and run this again; nothing was installed.
goto done
:no_plugins
echo The plugins folder is not there: %PLUGINS%
goto done
:backup_failed
echo The installed file could not be copied to release\my-builds; nothing was installed.
goto done
:copy_failed
echo The new file could not be copied to %TARGET%.
goto done

:done
if "%WAIT%"=="1" pause
exit /b %RESULT%
