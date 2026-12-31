@echo off
setlocal
set UE_ROOT=D:\ExtensionApp\ue\UE_5.9
set PROJECT_ROOT=D:\Project\game\ZJ_CampusDev\UE\ZhijiangCampus
set REVIEW_ROOT=D:\Project\game\ZJ_CampusDev\.review-build\Campus
set TEMP=%REVIEW_ROOT%\Temp
set TMP=%REVIEW_ROOT%\Temp
set LOCALAPPDATA=%REVIEW_ROOT%\Local
set APPDATA=%REVIEW_ROOT%\Roaming
set USERPROFILE=%REVIEW_ROOT%\Profile
set HOMEDRIVE=D:
set HOMEPATH=%REVIEW_ROOT%\Profile
if not exist "%TEMP%" mkdir "%TEMP%"
if not exist "%LOCALAPPDATA%" mkdir "%LOCALAPPDATA%"
if not exist "%APPDATA%" mkdir "%APPDATA%"
if not exist "%USERPROFILE%" mkdir "%USERPROFILE%"
start "YizhongDreamGame" /D "%PROJECT_ROOT%" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJECT_ROOT%\ZhijiangCampus.uproject" -game -unattended -NoLiveCoding -NoZenAutoLaunch -NoTrace -NoCrashReportClient -NoAnalytics -NoSplash -DDC=Local -DDC-ForceMemoryCache -LocalDataCachePath="%REVIEW_ROOT%\DDC" -UserDir="%REVIEW_ROOT%\GameUser" -Windowed -ResX=1440 -ResY=900
endlocal
