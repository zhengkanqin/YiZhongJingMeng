# Independent build of first-person props and the storm figure. Does not import the campus.
[CmdletBinding()]
param(
    [string]$Only='',
    [switch]$ReuseMaterials,
    [switch]$SkipBuild
)
if (!$SkipBuild) { & (Join-Path $PSScriptRoot 'BuildCampus.ps1') }
. (Join-Path $PSScriptRoot 'CampusEnvironment.ps1')
$python = (Get-Command python.exe).Source
$parts = @('-B',"$proj\Tools\DreamProps.py")
if ($Only) { $parts += @('--only',$Only) }
if ($ReuseMaterials) { $parts += '--reuse' }
Invoke-CampusProcess $python $parts 'PropGeometry'
$options = @($pr,'-run=CampusBuild',"-DreamProps=$t\Export\DreamProps.bin") + $common +
    @('-NullRHI','-NoShaderCompile','-stdout','-FullStdOutLogOutput',"-Abslog=$logs\PropImport.log")
Invoke-CampusProcess $ex $options 'PropImport'
if (!(Select-String -LiteralPath "$logs\PropImport.txt" -SimpleMatch 'CAMPUS_PROPS_SAVED=' -Quiet)) {
    throw 'Missing prop save confirmation in PropImport.txt.'
}
