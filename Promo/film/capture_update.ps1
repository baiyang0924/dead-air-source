# Export both takes from a packaged Windows client. Keep the raw frames for review.
param(
    [string]$Build='Refit',
    [string]$Tag='take220',
    [ValidateSet('Day','Dark','Both','Finish')][string]$Take='Both',
    [ValidateSet(1920,3840)][int]$Width=3840,
    [string]$Python='python'
)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\..\.."
if($Build -notmatch '^[a-zA-Z0-9_]+$' -or $Tag -notmatch '^[a-zA-Z0-9_]{1,26}$'){throw 'Use a short build name and a unique recording tag'}
$game=(Resolve-Path -LiteralPath "Release/$Build/Windows/TidefrontZQ/Binaries/Win64/TidefrontZQ-Win64-Shipping.exe").Path
$height=[int]($Width*9/16)
foreach($part in 'Day','Dark'){
    if($Take -ne 'Both' -and $part -ne $Take){continue}
    $id=$Tag+$part
    if(Test-Path -LiteralPath "Runs/User_$id"){throw "Recording $id already exists"}
    $volume=(Get-Item -LiteralPath '.').PSDrive
    if($volume.Free -lt 1920L*$Width*$height*4+5GB){throw 'Insufficient free space for an uncompressed take'}
    $kind=if($part -eq 'Day'){'feedback'}else{'duskfx'}
    & ./Tools/proof.ps1 $id $kind $Width $height -Game $game -More '-FieldRoll'
    if($LASTEXITCODE){throw "Could not record $part"}
    $src="Runs/User_$id/Saved/FieldQA/$id"
    & $Python Promo/film/update.py --take $part --folder $Tag --width $Width --source $src
    if($LASTEXITCODE){throw "Could not encode $part"}
}
if($Take -in 'Both','Finish'){
    & $Python Promo/film/update.py --take finish --folder $Tag --width $Width
    if($LASTEXITCODE){throw 'Editing failed'}
    & ffmpeg -hide_banner -nostdin -loglevel error -xerror -i "Runs/$Tag/gameplay.mp4" -f null -
    if($LASTEXITCODE){throw 'Full decoding failed'}
    Write-Output "Verified Runs/$Tag/gameplay.mp4"
}
