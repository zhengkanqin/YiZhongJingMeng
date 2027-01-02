[CmdletBinding()]
param(
  [switch]$Low,
  [switch]$Quick,
  [switch]$NoSound,
  [switch]$Images,
  [int]$Width,
  [int]$Height,
  [int[]]$Stages,
  [string]$BuildRoot
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
if(!$BuildRoot){$BuildRoot=Join-Path $root 'UE\Play\Windows'}
$BuildRoot=(Resolve-Path $BuildRoot).Path
$app=Join-Path $BuildRoot 'ZhijiangCampus\Binaries\Win64\ZhijiangCampus-Win64-Shipping.exe'
if(!(Test-Path -LiteralPath $app)){throw "没有找到 Shipping 包: $app"}
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss'
$dir=Join-Path $root ".review-build\Campus\Capture\Manual-$stamp"
New-Item -ItemType Directory -Path $dir -Force | Out-Null
if($Stages){$stopList=$Stages}
elseif($Quick){$stopList=500,501,503,511,513,514,520,521,531,550,554,559,566,570,574,593,603,623,626,645,650,654,655,663,675,687,690,695,699,700,701,702,703,704,705,706,707,708,709,710}
else{$stopList=(400..469)+(480..487)+(276..281)+(500..514)+(520..532)+(550..558)+(560..569)+@(559)+(570..599)+(600..776)+(800..923)}
$stops=$stopList -join '+'
$frames=68
$opts=@('-NoCrashReportClient','-NoSplash','-noanalytics','-NoTrace','-NoSaveConfig','-unattended','-nozenautolaunch','-windowed','-RenderOffscreen')
if(!$Width){$Width=if($Low){1280}else{1600}}
if(!$Height){$Height=if($Low){720}else{900}}
$opts+=@("-ResX=$Width","-ResY=$Height",'-ForceRes')
$opts+=if($Low){@('-d3d11','-CampusQuality=0')}else{@('-d3d12','-CampusQuality=1')}
$opts+=@('-NoVSync','-NoStartUpMovies','-CampusTour',"-CampusCapture=$dir","-CampusHome=$dir\TestHome","-UserDir=$dir\User","-CampusFrames=$frames","-CampusStops=$stops")
if(!$Images){$opts+='-CampusNoImages'}
if($NoSound){$opts+='-NoSound'}
$local=@{}
foreach($k in 'USERPROFILE','APPDATA','LOCALAPPDATA','TEMP','CUDA_CACHE_PATH'){
    $local[$k]=(New-Item -ItemType Directory -Path (Join-Path $dir $k)).FullName
}
$local['TMP']=$local['TEMP']
$p=Start-Process -FilePath $app -WorkingDirectory (Split-Path $app) -ArgumentList $opts -WindowStyle Hidden -Environment $local -PassThru -Wait
if($p.ExitCode -ne 0){throw "游戏退出码为 $($p.ExitCode)"}
$lines=Get-Content -LiteralPath (Join-Path $dir 'check.txt')
$ok=@($lines | Where-Object {$_ -match '^\d+ OK'}).Count
$expected=$stopList.Count
$failed=$lines -match 'FAIL'
if((-not ($lines -match 'FINISHED')) -or ($failed.Count -gt 0) -or $ok -ne $expected){throw "验收失败 OK=$ok expected=$expected $dir $failed"}
Write-Host "验收通过 $ok/$expected  $dir"
