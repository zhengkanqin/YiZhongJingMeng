#requires -Version 7.4
# Inspect only UE's own frame. No desktop capture, forced resolution or player profile.
[CmdletBinding()]
param([switch]$Low, [string]$BuildRoot)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..\..')).Path
if(!$BuildRoot){$BuildRoot=Join-Path $root 'UE\Play\Windows'}
$app=(Resolve-Path -LiteralPath (Join-Path $BuildRoot 'ZhijiangCampus\Binaries\Win64\ZhijiangCampus-Win64-Shipping.exe')).Path

Add-Type -AssemblyName System.Drawing
if(!('CampusDisplayProbe' -as [type])){
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class CampusDisplayProbe {
    [DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
    [DllImport("user32.dll")] static extern int GetSystemMetrics(int metric);
    [DllImport("shcore.dll")] public static extern int GetProcessDpiAwareness(IntPtr process, out int mode);
    public static int[] PrimaryPixels() {
        // A non-aware PowerShell host otherwise reports desktop dimensions in logical units.
        IntPtr old = SetThreadDpiAwarenessContext(new IntPtr(-4));
        if (old == IntPtr.Zero) throw new InvalidOperationException("Cannot query physical pixels");
        try { return new int[] { GetSystemMetrics(0), GetSystemMetrics(1) }; }
        finally { SetThreadDpiAwarenessContext(old); }
    }
}
'@
}
$width,$height=[CampusDisplayProbe]::PrimaryPixels()

function Test-CampusFrameRegion([Drawing.Bitmap]$Frame,[double]$X,[double]$Y) {
    # Test the right edge, bottom edge and their intersection in the daylight gate shot.
    $lo=765
    $hi=0
    for($i=0;$i -lt 16;++$i){
        for($j=0;$j -lt 16;++$j){
            $pixel=$Frame.GetPixel([int](($X+$i*.005)*$Frame.Width),[int](($Y+$j*.005)*$Frame.Height))
            $light=[int]$pixel.R+$pixel.G+$pixel.B
            $lo=[Math]::Min($lo,$light)
            $hi=[Math]::Max($hi,$light)
        }
    }
    if($hi-$lo -lt 6){throw "全屏画面区域 ($X, $Y) 缺少可辨识内容"}
}

$parent=[IO.Path]::GetFullPath((Join-Path $root '.review-build\Campus\Capture'))
$leaf='Fullscreen-'+[guid]::NewGuid().ToString('N')
$dir=(New-Item -ItemType Directory -Path (Join-Path $parent $leaf)).FullName
try {
    $envTest=@{}
    foreach($name in 'USERPROFILE','LOCALAPPDATA','APPDATA','TEMP','CUDA_CACHE_PATH'){
        $envTest[$name]=(New-Item -ItemType Directory -Path (Join-Path $dir $name)).FullName
    }
    $envTest['TMP']=$envTest['TEMP']
    $opts=@('-fullscreen','-unattended','-NoSaveConfig','-NoSplash','-NoSound','-NoTrace','-noanalytics',
        '-NoCrashReportClient','-nozenautolaunch','-CampusTour','-CampusStops=96','-CampusFrames=48',
        ('-CampusCapture="{0}"' -f $dir),('-CampusHome="{0}\Memories"' -f $dir),('-UserDir="{0}\User"' -f $dir))
    if($Low){$opts+=@('-d3d11','-CampusQuality=0')}
    $game=Start-Process -FilePath $app -WorkingDirectory (Split-Path $app) -ArgumentList $opts -Environment $envTest -WindowStyle Hidden -PassThru
    $mode=-1
    while(!$game.WaitForExit(200)){
        if([CampusDisplayProbe]::GetProcessDpiAwareness($game.Handle,[ref]$mode) -eq 0 -and $mode -eq 2){break}
    }
    $game.WaitForExit()
    if($game.ExitCode -ne 0){throw "全屏测试退出码 $($game.ExitCode)"}
    $report=Get-Content -LiteralPath (Join-Path $dir 'check.txt')
    if(!($report -match '^096 OK') -or !($report -match '^FINISHED')){throw '校门取景未完成'}
    if($mode -ne 2){throw "游戏未启用每显示器 DPI 感知，实际值 $mode"}
    $frame=[Drawing.Bitmap]::new((Join-Path $dir 'view-096.png'))
    try {
        if($frame.Width -ne $width -or $frame.Height -ne $height){
            throw "桌面 $width × $height，游戏帧 $($frame.Width) × $($frame.Height)"
        }
        Test-CampusFrameRegion $frame .91 .45
        Test-CampusFrameRegion $frame .45 .91
        Test-CampusFrameRegion $frame .91 .91
        Write-Host "全屏验收通过，游戏帧和桌面均为 $width × $height，右侧、底部和右下角均有画面"
    } finally { $frame.Dispose() }
} finally {
    $test=Get-Item -LiteralPath $dir -Force
    if($test.Parent.FullName -eq $parent -and $test.Name -eq $leaf -and !$test.LinkType){
        Remove-Item -LiteralPath $test.FullName -Recurse -Force
    }
}
