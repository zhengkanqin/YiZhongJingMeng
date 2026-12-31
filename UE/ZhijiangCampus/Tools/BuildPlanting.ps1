# Regenerate only the landscape library, retaining the other cooked campus assets.
[CmdletBinding()]
param([switch]$SkipBuild,[switch]$ReuseGeometry)
. (Join-Path $PSScriptRoot 'CampusEnvironment.ps1')
if(!$ReuseGeometry){
    Invoke-CampusProcess (Get-Command node.exe).Source @("$proj/Tools/Details.cjs") 'Surfaces'
    Invoke-CampusProcess (Get-Command python.exe).Source @('-B',"$proj/Tools/PrepareCampus.py") 'Prepare'
}
if(!$SkipBuild){ & (Join-Path $PSScriptRoot 'BuildCampus.ps1') }
$groups='Ground+Ying_Garden+Hui_Garden+Cui_Garden+Grove0+Grove1+Grove2+Grove3+Grove4+Leaves0+Leaves1+Leaves2+Leaves3+Leaves4+Lawn0+Lawn1+Lawn2'
$flags=$common+@('-NullRHI','-NoShaderCompile','-stdout','-FullStdOutLogOutput')
$opts=@($pr,'-run=CampusBuild',"-Only=$groups",'-Planting')+$flags+@("-Abslog=$logs/Planting.log")
Invoke-CampusProcess $ex $opts 'Planting'
if(!(Select-String -LiteralPath "$logs/Planting.txt" -SimpleMatch 'CAMPUS_MAP_SAVED=1' -Quiet)){throw 'Landscape import failed'}
# Only the map texture needs new tree locations. Leave the physical path mesh alone.
Invoke-CampusProcess (Get-Command node.exe).Source @("$proj/Tools/FieldArt.cjs") 'FieldArt'
$opts=@($pr,'-run=CampusBuild',"-FieldArt=$t/Export")+$flags+@("-Abslog=$logs/FieldImport.log")
Invoke-CampusProcess $ex $opts 'FieldImport'
if(@(Select-String -LiteralPath "$logs/FieldImport.txt" -SimpleMatch 'CAMPUS_UI_SAVED=').Count -ne 2){throw 'Campus chart failed to import'}
