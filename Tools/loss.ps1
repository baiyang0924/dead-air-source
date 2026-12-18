param([int]$Peers=4)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
& ./Tools/core.ps1 linkloss
if($LASTEXITCODE){exit $LASTEXITCODE}
& ./.work/core/Release/linkloss.exe $Peers
exit $LASTEXITCODE
