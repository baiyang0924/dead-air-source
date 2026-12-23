param([string]$Action='Editor',[string]$Engine='F:\UE5\UE_5.9\Engine',[string]$Campus='F:\ZQStudio\Weather13',[int]$Jobs=5,[string]$ID='Build',[switch]$Iterate)
$ErrorActionPreference="Stop"
Set-Location "$PSScriptRoot\.."
$base=(Get-Location).Path
if($env:TF_ENGINE -and !$PSBoundParameters.ContainsKey('Engine')){$Engine=$env:TF_ENGINE}
if($env:TF_WEATHER -and !$PSBoundParameters.ContainsKey('Campus')){$Campus=$env:TF_WEATHER}
New-Item -ItemType Directory -Force -Path 'Runs' | Out-Null
if(!$env:UE_SDKS_ROOT -and (Test-Path "$Campus\BuildData\SDKs")){ $env:UE_SDKS_ROOT="$Campus\BuildData\SDKs" }
$project="$base\Game\TidefrontZQ.uproject"
$env:CAMPUS_SOURCE="$Campus\BuildData\Scene"
function Build-TideGame([string]$target,[string]$cfg){
    & "$Engine\Build\BatchFiles\Build.bat" $target Win64 $cfg "-Project=$project" -WaitMutex "-MaxParallelActions=$Jobs" -NoHotReloadFromIDE -NoUBA -Compiler=VisualStudio2022 -NoLiveCoding
    if ($LASTEXITCODE) {exit $LASTEXITCODE}
}
if($Action -eq 'Editor'){Build-TideGame 'TidefrontZQEditor' 'Development'}
if($Action -eq 'Shipping' -or $Action -eq 'Package'){Build-TideGame 'TidefrontZQ' 'Shipping'}
if($Action -eq 'Package' -or $Action -eq 'Stage'){
    if ($ID -notmatch "^[A-Za-z0-9_]+$") {throw "Invalid archive name."}
    $a=@('BuildCookRun',"-project=$project",'-installed','-nop4','-platform=Win64','-clientconfig=Shipping','-skipbuild','-skipbuildeditor','-nocompileeditor','-nocompile','-nocompileuat','-cook','-AdditionalCookerOptions=-SkipZenStore','-map=/Game/Zhongqiao','-stage','-pak','-iostore','-compressed','-archive',"-archivedirectory=$base\Release\$ID",'-nodebuginfo','-unattended','-utf8output','-noP4','-NoUBTMakefiles')
    if($Iterate){$a+='-iterate'}
    & "$Engine\Build\BatchFiles\RunUAT.bat" @a
    exit $LASTEXITCODE
}
if($Action -eq 'Village' -or $Action -eq 'Noel' -or $Action -eq 'Breakaway' -or $Action -eq 'Hero' -or $Action -eq 'Curtain' -or $Action -eq 'Plume' -or $Action -eq 'Residence' -or $Action -eq 'Scorch' -or $Action -eq 'Hangar' -or $Action -eq 'Trails' -or $Action -eq 'Shelter' -or $Action -eq 'Front' -or $Action -eq 'FieldArt' -or $Action -eq 'Damage' -or $Action -eq 'Actors'){
   & "$Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -run=FieldArt "-Make=$Action" -unattended -nosound -nosplash -NoLiveCoding -NullRHI -NoP4 -NoSourceControl -stdout -utf8output -culture=en "-abslog=$base\Runs\bake$Action.log"
   exit $LASTEXITCODE
}
exit 0
