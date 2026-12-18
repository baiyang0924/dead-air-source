param([string]$Build='Air',[string]$Id='master')
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/../.."
if ($Build -notmatch '^[a-zA-Z0-9_]+$' -or $Id -notmatch '^[a-zA-Z0-9_]+$') {throw 'Invalid take or build name'}
$dir="Runs/User_$Id"
if(Test-Path -LiteralPath $dir){throw "Take $dir already present, choose another ID"}
$game=(Resolve-Path "Release/$Build/Windows/TidefrontZQ/Binaries/Win64/TidefrontZQ-Win64-Shipping.exe").Path
& ./Tools/proof.ps1 $Id spot 3840 2160 -Game $game -More '-ForceRes'
if($LASTEXITCODE){exit $LASTEXITCODE}
$dir+="/Saved/FieldQA/$Id"
if((Get-Item "$dir/image.bgra").Length -ne 63700992000 -or (Get-Item "$dir/sound.s16").Length -ne 8192000){throw "Incomplete $Id"}
Write-Output "MASTER COMPLETE $dir"
