@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -no_logo -arch=x64 -host_arch=x64
if errorlevel 1 exit /b 1
msbuild SD1.vcxproj /t:Build /p:Configuration=Release /p:Platform=x64 /m
exit /b %errorlevel%
