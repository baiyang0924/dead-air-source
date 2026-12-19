# Record only into a fresh QA workspace. The public game client and
# the QA client are the same binary. Raw captures can exceed 60 GB each.
param(
    [string]$Build='Airfield',
    [string]$Tag='take230',
    [ValidateSet('traffic','flightdeck','sortie','lookout','all','finish')][string]$Take='all',
    [ValidateSet(1920,3840)][int]$Width=3840,
    [string]$Python='python',
    [string]$Game='',
    [switch]$KeepRaw
)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\..\.."
if($Build -notmatch '^[a-zA-Z0-9_]+$' -or $Tag -notmatch '^[a-zA-Z0-9_]{1,23}$'){throw 'Use a short recording tag'}
if(!$Game){$Game="Release/$Build/Windows/TidefrontZQ/Binaries/Win64/TidefrontZQ-Win64-Shipping.exe"}
$Game=(Resolve-Path -LiteralPath $Game).Path
$frames=[ordered]@{traffic=1569;flightdeck=1523;sortie=1869;lookout=879}
$height=[int]($Width*9/16)
foreach($kind in $frames.Keys){
    if($Take -ne 'all' -and $Take -ne $kind){continue}
    $id=$Tag+'_'+$kind
    if(Test-Path -LiteralPath "Runs/User_$id"){throw "Use a fresh tag for $id"}
    $volume=(Get-Item -LiteralPath '.').PSDrive
    if($volume.Free -lt 4L*$frames[$kind]*$Width*$height+6GB){throw 'Insufficient space for raw capture'}
    Write-Output "CAPTURE $id $Width $height $Game"
    & ./Tools/proof.ps1 $id $kind $Width $height -Game $Game -More '-FieldRoll'
    if($LASTEXITCODE){throw "Capture failed $id"}
    $src="Runs/User_$id/Saved/FieldQA/$id"
    & $Python Promo/film/sortie.py --take $kind --folder $Tag --width $Width --source $src
    if($LASTEXITCODE){throw "Could not encode $id"}
    if(!$KeepRaw){
        # Retire only the just-recorded scratch file after frame and decode checks.
        $data=Get-Item -LiteralPath "$src/image.bgra"
        $expected=[IO.Path]::GetFullPath((Join-Path (Get-Location).Path "$src/image.bgra"))
        if($data.LinkType -or ($data.FullName -ne $expected) -or $data.Length -ne 4L*$frames[$kind]*$Width*$height){throw 'Unexpected raw file'}
        Remove-Item -LiteralPath $data.FullName
    }
    Write-Output "DONE $id"
}
if($Take -in 'all','finish'){
    & $Python Promo/film/sortie.py --take finish --folder $Tag --width $Width
    if($LASTEXITCODE){throw 'Edit failed'}
    & ffmpeg -nostdin -hide_banner -v error -xerror -i "Runs/$Tag/gameplay.mp4" -f null -
    if($LASTEXITCODE){throw 'Full decode failed'}
    Write-Output "EDIT VERIFIED $Width x $height 60 fps"
}
