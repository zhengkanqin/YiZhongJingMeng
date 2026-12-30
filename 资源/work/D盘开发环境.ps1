# 在 PowerShell 中用 . .\D盘开发环境.ps1 载入本次项目的 D 盘工作环境。
# 只设置当前 PowerShell 进程，不修改系统全局变量。
$ErrorActionPreference = 'Stop'
$ProjectRoot = 'D:\Project\game\一中'
$WorkRoot = Join-Path $ProjectRoot '.review-build'
$env:TEMP = Join-Path $WorkRoot 'tmp'
$env:TMP = $env:TEMP
$env:TMPDIR = $env:TEMP
$env:PIP_CACHE_DIR = Join-Path $WorkRoot 'pip-cache'
$env:npm_config_cache = Join-Path $WorkRoot 'npm-cache'
$env:CUDA_CACHE_PATH = Join-Path $WorkRoot 'cuda'
$env:OPTIX_CACHE_PATH = Join-Path $WorkRoot 'optix'
$env:BLENDER_USER_RESOURCES = Join-Path $WorkRoot 'BlenderUser'
$env:BLENDER_USER_CONFIG = Join-Path $WorkRoot 'BlenderUser\config'
$env:BLENDER_USER_CACHE = Join-Path $WorkRoot 'BlenderUser\cache'
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath', (Join-Path $WorkRoot 'UE-DDC'), 'Process')
$paths = @(
  $env:TEMP, $env:PIP_CACHE_DIR, $env:npm_config_cache,
  $env:CUDA_CACHE_PATH, $env:OPTIX_CACHE_PATH,
  $env:BLENDER_USER_CONFIG, $env:BLENDER_USER_CACHE,
  (Join-Path $WorkRoot 'UE-DDC')
)
foreach ($path in $paths) {
  [System.IO.Directory]::CreateDirectory($path) | Out-Null
}
Write-Host "D盘工作环境已载入：$WorkRoot"
Write-Host "UE 本地 DDC：$([Environment]::GetEnvironmentVariable('UE-LocalDataCachePath', 'Process'))"
