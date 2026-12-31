# Bake navigation, inventory and the world-space walkway mesh without resaving the level.
[CmdletBinding()]
param([switch]$SkipBuild)
if(!$SkipBuild){ & (Join-Path $PSScriptRoot 'BuildCampus.ps1') }
. (Join-Path $PSScriptRoot 'CampusEnvironment.ps1')
Invoke-CampusProcess (Get-Command node.exe).Source @("$proj\Tools\FieldArt.cjs") 'FieldArt'
$options=@($pr,'-run=CampusBuild',"-FieldArt=$t\Export")+$common+@('-NullRHI','-NoShaderCompile','-stdout','-FullStdOutLogOutput',"-Abslog=$logs\FieldImport.log")
Invoke-CampusProcess $ex $options 'FieldImport'
if(@(Select-String -LiteralPath "$logs\FieldImport.txt" -SimpleMatch 'CAMPUS_UI_SAVED=').Count -ne 2){throw 'Missing chart or ink atlas.'}
$paths=@($pr,'-run=CampusBuild',"-DreamProps=$t\Export\CampusLinks.bin")+$common+@('-NullRHI','-NoShaderCompile','-stdout','-FullStdOutLogOutput',"-Abslog=$logs\CampusLinks.log")
Invoke-CampusProcess $ex $paths 'CampusLinks'
if(!(Select-String -LiteralPath "$logs\CampusLinks.txt" -SimpleMatch 'CAMPUS_PROPS_SAVED=1 ' -Quiet)){throw 'Missing walkway mesh.'}
