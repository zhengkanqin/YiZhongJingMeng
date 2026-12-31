@echo off
setlocal
cd /d "%~dp0"
set "GAME=%~dp0UE\Play\Windows\ZhijiangCampus\Binaries\Win64"
set "DATA=%~dp0UE\Play\User"
set "MEM=%~dp0UE\Play\Memories"
if not exist "%GAME%\ZhijiangCampus-Win64-Shipping.exe" (
  echo Cannot locate the game in UE\Play\Windows.
  pause
  exit /b 2
)
for %%D in (Temp Local Roaming Profile CUDA) do if not exist "%DATA%\%%D" mkdir "%DATA%\%%D"
if not exist "%MEM%\Photos" mkdir "%MEM%\Photos"
set "TEMP=%DATA%\Temp"
set "TMP=%TEMP%"
set "TMPDIR=%TEMP%"
set "LOCALAPPDATA=%DATA%\Local"
set "APPDATA=%DATA%\Roaming"
set "USERPROFILE=%DATA%\Profile"
set "CUDA_CACHE_PATH=%DATA%\CUDA"
set "HOMEDRIVE=%~d0"
set "HOMEPATH=%USERPROFILE:~2%"
set "FLAGS=-noanalytics -NoTrace -nozenautolaunch -NoCrashReportClient -noSaveConfig -fullscreen"
if /i "%~1"=="low" set "FLAGS=%FLAGS% -d3d11 -CampusQuality=0"
start "" /d "%GAME%" "%GAME%\ZhijiangCampus-Win64-Shipping.exe" %FLAGS% "-UserDir=%DATA%" "-CampusHome=%MEM%"
endlocal
