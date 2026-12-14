@echo off
setlocal
call build-gui.bat
if errorlevel 1 exit /b %errorlevel%
set "ISCC=%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" set "ISCC=C:\Program Files (x86)\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" set "ISCC=C:\Program Files\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" (
    echo Inno Setup compiler was not found. Install Inno Setup 6 first.
    exit /b 1
)
"%ISCC%" installer.iss
exit /b %errorlevel%
