# Rebuild the architectural shells that used to contain fixed open leaves.
# The rest of the existing campus asset library is reused.
[CmdletBinding()]
param([switch]$SkipBuild,[switch]$ReuseGeometry,[switch]$PropsOnly)
. (Join-Path $PSScriptRoot 'CampusEnvironment.ps1')
$python=(Get-Command python.exe).Source
if(!$PropsOnly -and !$ReuseGeometry){
    if(!(Test-Path "$t/Geometry/shapely/__init__.py")){
        & $python -B -c "import shapely as sh; assert hasattr(sh,'constrained_delaunay_triangles')" 2>$null
        if($LASTEXITCODE -ne 0){
            Invoke-CampusProcess $python @('-B','-m','pip','install','--target',"$t/Geometry",'--no-cache-dir','--no-compile','--no-deps','--only-binary=:all:','--disable-pip-version-check','shapely==2.1.2') 'Geometry'
        }
    }
    Invoke-CampusProcess (Get-Command node.exe).Source @("$proj/Tools/Details.cjs") 'Surfaces'
    Invoke-CampusProcess $python @('-B',"$proj/Tools/PrepareCampus.py") 'Prepare'
}
if(!$SkipBuild){ & (Join-Path $PSScriptRoot 'BuildCampus.ps1') }
$flags=$common+@('-NullRHI','-NoShaderCompile','-stdout','-FullStdOutLogOutput')
if(!$PropsOnly){
    $groups='Ying_West+Ying_East+Ying_FrontWest+Ying_FrontEast+Hui_West+Hui_East+Hui_FrontWest+Hui_FrontEast+Cui_West+Cui_East+Cui_FrontWest+CultureWest+CultureEast+Residence+CoreRooms+Arts+Auditorium+Gym+LobbyRooms'
    $opts=@($pr,'-run=CampusBuild',"-Only=$groups",'-RoomLights')+$flags+@("-Abslog=$logs/RoomShells.log")
    Invoke-CampusProcess $ex $opts 'RoomShells'
    if(!(Select-String -LiteralPath "$logs/RoomShells.txt" -SimpleMatch 'CAMPUS_MAP_SAVED=1' -Quiet)){throw 'Room shell import did not finish'}
}
Invoke-CampusProcess $python @('-B',"$proj/Tools/DoorProps.py") 'DoorPropsGeometry'
$opts=@($pr,'-run=CampusBuild',"-DoorProps=$t/Export/RoomDoors.bin")+$flags+@("-Abslog=$logs/DoorPropsImport.log")
Invoke-CampusProcess $ex $opts 'DoorPropsImport'
if(!(Select-String -LiteralPath "$logs/DoorPropsImport.txt" -SimpleMatch 'ROOM_DOOR_ASSETS_SAVED=5' -Quiet)){throw 'Missing door meshes'}
