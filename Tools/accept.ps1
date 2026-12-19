param([string]$Id='Build',[string]$Prefix=('run'+(Get-Date -Format 'yyMMddHHmmss')+'_'),[string]$Game='',[switch]$NoMatch)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
if($Id -notmatch '^[A-Za-z0-9_]+$' -or $Prefix -notmatch '^[A-Za-z0-9_]+$'){throw 'Invalid build or prefix'}
if(!$Game){$Game=(Resolve-Path "Release/$Id/Windows/TidefrontZQ/Binaries/Win64/TidefrontZQ-Win64-Shipping.exe").Path}
if(!(Test-Path -LiteralPath $Game)){throw "Missing game $Game"}
$cases='scene','skylab','weather','loadouts','menus','rides','residence','chime','peal','eave','dispatch','portrait','stilllife','daybreak','fallout','ash','blackout','steady','gallery','sortie','lookout','flightdeck','traffic','feedback','wetfx','duskfx','patrol','structures','roof','inspect','skyhost','link'
if(!$NoMatch){$cases+='match'}
foreach ($name in $cases) {
  $tag=$Prefix+$name
  if((Test-Path "Runs/User_$tag") -or (Test-Path "Runs/User_$($tag)_host")){throw "$tag already exists. Choose a new prefix."}
  Write-Output ("BEGIN {0} {1:HH:mm:ss}" -f $tag,(Get-Date))
  if($name -eq 'link'){
    & ./Tools/pair.ps1 $tag -Game $Game
  }else{
    & ./Tools/proof.ps1 $tag $name 1600 900 -Game $Game
    if($LASTEXITCODE){throw "Failed $tag with exit code $LASTEXITCODE"}
  }
  Write-Output ("PASS {0} {1:HH:mm:ss}" -f $tag,(Get-Date))
}
& ./Tools/walk_suite.ps1 -Label ($Prefix+'suite') -Game $Game
if($LASTEXITCODE){throw 'Walk launch failed'}
& ./Tools/walk_suite.ps1 -Label ($Prefix+'portal') -Portal -Game $Game
if($LASTEXITCODE){throw 'Home portal failed'}
Write-Output "$Id ALL PASS"
