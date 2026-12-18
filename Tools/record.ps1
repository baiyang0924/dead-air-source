param([string]$Build='Build',[string]$Prefix='review_', [string]$Python='.\.work\env\Scripts\python.exe',
      [ValidateSet('both','reel','season')][string]$Select='both',[switch]$RawOnly,[switch]$EncodeOnly)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
if($Build -notmatch '^[A-Za-z0-9_]+$' -or $Prefix -notmatch '^[A-Za-z0-9_]+$' -or ($RawOnly -and $EncodeOnly)){throw 'Invalid options'}
if(!$EncodeOnly){$Game=(Resolve-Path "Release/$Build/Windows/TidefrontZQ/Binaries/Win64/TidefrontZQ-Win64-Shipping.exe").Path}
$clips=[ordered]@{'season'='weather';'reel'='games'}
foreach($kind in $clips.Keys){
    if($Select -notin 'both',$kind){continue}
    $tag=$Prefix+$clips[$kind]
    if(!$EncodeOnly){
        if(Test-Path "Runs/User_$tag"){throw "$tag is already in use. Choose another prefix."}
        Write-Output "Recording $tag"
        & ./Tools/proof.ps1 $tag $kind 1920 1080 -Game $Game
        if($LASTEXITCODE){throw "Failed to capture $tag"}
    }
    if(!$RawOnly){
        Write-Output "Checking and encoding $tag"
        & ./Tools/film.ps1 $tag $kind -Python $Python
        if($LASTEXITCODE){throw "Failed to encode $tag"}
    }
}
Write-Output 'Recording task complete'

