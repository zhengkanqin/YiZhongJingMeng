# Current-process settings only. The D: junction avoids C++ compiler issues with non-ASCII paths.
$ErrorActionPreference = 'Stop'
$ue = if ($env:YIZHONG_UE_ROOT) {
    [IO.Path]::GetFullPath($env:YIZHONG_UE_ROOT)
} else {
    'D:\ExtensionApp\ue\UE_5.9'
}
$projectReal = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$root = [IO.Path]::GetFullPath((Join-Path $projectReal '..\..'))
if ($root -match '[^\x00-\x7F]') {
    $aliasDir = Join-Path (Split-Path $root -Parent) 'ZJ_CampusDev'
    if (!(Test-Path -LiteralPath $aliasDir)) {
        New-Item -ItemType Junction -Path $aliasDir -Target $root | Out-Null
    }
    $actualTarget = (Get-Item -LiteralPath $aliasDir -Force).Target
    if (!$actualTarget -or ([IO.Path]::GetFullPath([string]$actualTarget).TrimEnd('\') -ne $root.TrimEnd('\'))) {
        throw 'ZJ_CampusDev must be a junction to this workspace. No files have been replaced.'
    }
    $root = $aliasDir
}
if (![IO.Path]::IsPathRooted($root) -or $root -notlike 'D:\*') {throw 'This build script is configured for D:.'}
$proj=Join-Path $root 'UE\ZhijiangCampus'
$pr=Join-Path $proj 'ZhijiangCampus.uproject'
$t=Join-Path $root '.review-build\Campus'
$logs=Join-Path $t 'Logs'
$ex=Join-Path $ue 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$ed=Join-Path $ue 'Engine\Binaries\Win64\UnrealEditor.exe'
$bl=Join-Path $ue 'Engine\Build\BatchFiles\Build.bat'
$uat=Join-Path $ue 'Engine\Build\BatchFiles\RunUAT.bat'
$env:TEMP=Join-Path $t 'Temp';$env:TMP=$env:TEMP;$env:TMPDIR=$env:TEMP
$env:PYTHONDONTWRITEBYTECODE='1';$env:PYTHONUTF8='1'
$env:NUGET_PACKAGES=Join-Path $t 'Nuget'
$env:DOTNET_CLI_HOME=Join-Path $t 'Dotnet'
$env:DOTNET_NOLOGO='1';$env:DOTNET_CLI_TELEMETRY_OPTOUT='1';$env:DOTNET_SKIP_FIRST_TIME_EXPERIENCE='1'
$env:UE_TELEMETRY_DISABLED='1'
$env:CUDA_CACHE_PATH=Join-Path $t 'CUDA';$env:OPTIX_CACHE_PATH=Join-Path $t 'OptixCache'
$env:PIP_CACHE_DIR=Join-Path $t 'PipCache';$env:npm_config_cache=Join-Path $t 'NpmCache'
$env:BLENDER_USER_RESOURCES=Join-Path $t 'BlenderConfig'
$env:uebp_LogFolder=Join-Path $t 'UATLog'
$env:uebp_FinalLogFolder=$env:uebp_LogFolder
$env:UE_ENGINE_DIRECTORY=$ue
$env:campus_root=$root;$env:campus_build=$t
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$t\DDC",'Process')
$localSdk = Join-Path $t 'SDK'
if (Test-Path -LiteralPath (Join-Path $localSdk 'HostWin64\Win64')) {
    $env:UE_SDKS_ROOT = $localSdk
}
foreach ($sub in 'Local','Roaming','Profile','DDC','Temp','User','Logs','Nuget','Dotnet','CUDA','OptixCache','PipCache','NpmCache','BlenderConfig','UBA','SDK','Capture','Export') {
    [void][IO.Directory]::CreateDirectory((Join-Path $t $sub))
}
$env:LOCALAPPDATA="$t\Local"
$env:APPDATA="$t\Roaming"
$env:USERPROFILE="$t\Profile"
$env:HOMEDRIVE='D:'
$env:HOMEPATH=$env:USERPROFILE.Substring(2)
$env:uebp_LOCAL_ROOT=$ue
$common = @('-unattended','-noanalytics','-NoCrashReportClient','-NoLiveCoding','-NoZenAutoLaunch','-DDC=(Local)',"-LocalDataCachePath=$t\DDC","-UserDir=$t\User",'-nop4','-NoTrace','-NoSplash','-NoSound','-NoSaveConfig','-CoreLimit=12','-LogicalCoreLimit=12')
if (!(Test-Path -LiteralPath $ex)) { throw "Missing Unreal Engine at $ue" }
if (!(Test-Path -LiteralPath $pr)) { throw "Missing project at $pr" }
function Invoke-CampusProcess {
    param([string]$Program,[string[]]$Options,[string]$OutputName)
    $File=Join-Path $logs "$OutputName.txt"
    Write-Host ">> $OutputName    $File"
    & $Program @Options *> $File
    $Exit=$LASTEXITCODE
    Get-Content -LiteralPath $File -Tail 10
    if ($Exit -ne 0) { throw "$OutputName exited with $Exit . Check $File" }
}

