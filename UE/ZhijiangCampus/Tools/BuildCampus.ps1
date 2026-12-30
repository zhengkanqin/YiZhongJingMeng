# Run under PowerShell 7. The usual edit-workflow requires only -Edit.
[CmdletBinding()]
param(
    [switch] $Edit,
    [switch] $Package,
    [switch] $Regenerate
)
. (Join-Path $PSScriptRoot 'CampusEnvironment.ps1')
function Build-CampusTarget([string]$Target,[string]$Config) {
    $parts=@($Target,'Win64',$Config,"-Project=$pr",'-MaxParallelActions=4','-NoHotReloadFromIDE','-NoUBTMakefiles','-NoUBA',"-UBARootDir=$t\UBA",'-WaitMutex',"-Log=$logs\UBT-$Target-$Config.log")
    Invoke-CampusProcess -Program $bl -Options $parts -OutputName "Build-$Target-$Config"
}
$ready=(Test-Path "$proj\Binaries\Win64\UnrealEditor-ZhijiangCampus.dll") -and (Test-Path "$proj\Binaries\Win64\UnrealEditor-CampusTools.dll")
if($Regenerate) {
    # Replaces ONLY automatically imported campus assets + the initial map. Keep hand edits on a separate map.
    $python=(Get-Command python.exe).Source
    $node=(Get-Command node.exe).Source
    $deps=Join-Path $t 'Geometry'
    if(!(Test-Path "$deps\shapely\__init__.py")){
        & $python -B -c "import shapely as sh; assert hasattr(sh,'constrained_delaunay_triangles')" 2>$null
        if($LASTEXITCODE -ne 0) {
            Invoke-CampusProcess $python @('-B','-m','pip','install','--target',$deps,'--no-cache-dir','--no-compile','--no-deps','--only-binary=:all:','--disable-pip-version-check','shapely==2.1.2') 'Geometry'
        }
    }
    Invoke-CampusProcess $node @("$proj\Tools\Details.cjs") 'Surfaces'
    Invoke-CampusProcess $python @('-B',"$proj\Tools\PrepareCampus.py") 'Prepare'
}
if(!$ready -or !$Edit -or $Regenerate -or $Package) { Build-CampusTarget 'ZhijiangCampusEditor' 'Development' }
if($Regenerate) {
    $parts=@($pr,'-run=CampusBuild')+$common+@('-NullRHI','-NoShaderCompile','-stdout','-FullStdOutLogOutput',"-Abslog=$logs\Import.log")
    Invoke-CampusProcess $ex $parts 'Import'
}
if($Package) {
    Build-CampusTarget 'ZhijiangCampus' 'Shipping'
    $cookArgs=@($pr,'-run=cook')+$common+@('-TargetPlatform=Windows','-SkipZenStore','-Map=/Game/Maps/Campus','-NoLogTimes','-UTF8Output','-stdout','-FullStdOutLogOutput','-CookProcessCount=1',"-Abslog=$logs\Cook.log")
    Invoke-CampusProcess $ex $cookArgs 'Cook'
    $stageArgs=@('-nocompile','-nocompileuat','-nop4','-utf8output','BuildCookRun',"-project=$pr",'-nop4','-unattended','-platform=Win64','-clientconfig=Shipping','-NoCompileEditor','-SkipBuildEditor','-skipbuild','-skipcook','-stage','-pak','-iostore','-compressed','-nodebuginfo','-SkipZenStore','-NoZenAutoLaunch',"-stagingdirectory=$root\UE\Play")
    Invoke-CampusProcess $uat $stageArgs 'Stage'
    Write-Host "Playable build in $root\UE\Play\Windows"
}
if($Edit) {
    $options=@($pr,'-noanalytics','-NoLiveCoding','-NoZenAutoLaunch','-DDC=(Local)',"-LocalDataCachePath=$t\DDC","-UserDir=$t\User",'-nop4','-NoTrace','-CoreLimit=12','-LogicalCoreLimit=12')
    $quoted = $options | ForEach-Object { if ($_ -match '\s') { '"' + $_ + '"' } else { $_ } }
    Start-Process -FilePath $ed -ArgumentList $quoted -WorkingDirectory $proj -WindowStyle Normal |Out-Null
}
