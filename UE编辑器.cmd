@echo off
setlocal
cd /d "%~dp0"
pwsh.exe -NoProfile -File "%~dp0UE\ZhijiangCampus\Tools\BuildCampus.ps1" -Edit
if errorlevel 1 pause
endlocal
