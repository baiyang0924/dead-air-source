# Capture only the installed Windows game. Each pass owns an empty UserDir.
param([string]$Build='Residence',[string]$Tag='rooms240',
      [string]$Takes='entry+study+evening+dispatch+chime+peal+eave+traffic',
      [ValidateSet(1920,3840)][int]$Width=3840,[string]$Game='',
      [string]$Python='python',[switch]$KeepRaw,[switch]$Continuity)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\..\.."
if($Build -notmatch '^[A-Za-z0-9_]+$' -or $Tag -notmatch '^[A-Za-z0-9_]{1,24}$'){throw 'Bad filename'}
if(!$Game){$Game="Release/$Build/Windows/TidefrontZQ/Binaries/Win64/TidefrontZQ-Win64-Shipping.exe"}
$exe=(Resolve-Path -LiteralPath $Game).Path
$frames=@{entry=1650;study=1680;evening=1260;dispatch=1110;chime=1349;peal=1349;eave=1349;steady=934;portrait=1110;stilllife=990;daybreak=1829;ash=1829;fallout=1829;traffic=1569}
$height=[int]($Width*9/16)
foreach($kind in $Takes.Split('+')){
    if(!$frames.Contains($kind)){throw "Unknown pass $kind"}
    $id=$Tag+'_'+$kind
    $raw="Runs/User_$id/Saved/FieldQA/$id/image.bgra"
    if((Test-Path -LiteralPath "Runs/User_$id") -or (Test-Path -LiteralPath "Runs/$Tag/$kind.mp4")){throw "Use a fresh tag for $id"}
    $size=4L*$frames[$kind]*$Width*$height
    if((Get-Item -LiteralPath '.').PSDrive.Free -lt $size+13GB){throw 'Insufficient scratch space'}
    Write-Output ("BEGIN {0} at {1:HH:mm:ss}" -f $kind,(Get-Date))
    $flags=if($Continuity){'-FieldRoll -FieldContinuity'}else{'-FieldRoll'}
    if($Continuity -and $kind -eq 'dispatch'){$flags+=' -FieldProfile'}
    & ./Tools/proof.ps1 $id $kind $Width $height -Game $exe -More $flags
    if($LASTEXITCODE){throw "Recording failed $id"}
    & $Python Promo/film/store_rooms.py $Tag $kind $Width $frames[$kind]
    if($LASTEXITCODE){throw "Intermediate or decode failed $id"}
    if(!$KeepRaw){
        $data=Get-Item -LiteralPath $raw
        $expected=[IO.Path]::GetFullPath((Join-Path (Get-Location).Path $raw))
        if($data.LinkType -or ($data.FullName -ne $expected) -or $data.Length -ne $size){throw "Unexpected capture $id"}
        Remove-Item -LiteralPath $data.FullName
    }
    Write-Output ("FINISHED {0} at {1:HH:mm:ss}" -f $kind,(Get-Date))
}
Write-Output 'CAPTURES PASS'
