param([string]$ID='Build',[switch]$Bake,[switch]$All,[switch]$Iterate,[switch]$Rebuild)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
if($ID -notmatch '^[A-Za-z0-9_]+$'){throw 'Invalid destination'}
New-Item -ItemType Directory -Force -Path 'Runs' | Out-Null
if($Rebuild){
    & ./Tools/test.ps1
    if($LASTEXITCODE){exit $LASTEXITCODE}
}
& ./Tools/ue.ps1 Editor
if($LASTEXITCODE){exit $LASTEXITCODE}
if($All -or $Bake){
    if($All){ & ./Tools/ue.ps1 FieldArt }else{ & ./Tools/ue.ps1 Actors }
    if($LASTEXITCODE){exit $LASTEXITCODE}
    # The variant materials and close meshes override shared base assets.
    $passes=@('Hero','Curtain','Breakaway','Residence')
    if((Test-Path -LiteralPath 'Art/bake/noel.json') -and (Test-Path -LiteralPath 'Art/bake/Borealis.png')){
        $passes+='Noel'
        if(Test-Path -LiteralPath 'Art/bake/village.json'){ $passes+='Village' }
    }
    foreach($pass in $passes){
        & ./Tools/ue.ps1 $pass
        if($LASTEXITCODE){exit $LASTEXITCODE}
    }
    $spec=Get-Content Art/bake/field.json -Raw | ConvertFrom-Json -AsHashtable
    # Only retire obsolete, generated actor textures and instances. Never cross
    # into the original campus material library or the map.
    foreach ($kind in 'Textures','Materials'){
        $group=$spec[$kind.ToLowerInvariant()]
        if($group.Count -lt 100){throw 'Art manifest is incomplete'}
        $dst=New-Item -ItemType Directory -Path ".work/replaced/$kind" -Force
        foreach ($p in Get-ChildItem -Path "Game/Content/Field/$kind" -File -Filter '*.uasset'){
            if(!$group.Contains($p.BaseName) -and ($p.BaseName -match '^T_[DPN]_[0-9a-f]{12}$|^I_[A-Za-z0-9_]+_[0-9]{1,2}$|^I_(Can|Case|Brake)$')){
                Move-Item -LiteralPath $p.FullName -Destination $dst.FullName -Force
            }
        }
    }
}
& ./Tools/ue.ps1 Package -ID $ID -Iterate:$Iterate
if($LASTEXITCODE){exit $LASTEXITCODE}
if(!(Test-Path "Release/$ID/Windows/TidefrontZQ.exe")){throw "Missing packaged game"}
if(Test-Path ./Tools/bundle.ps1){ & ./Tools/bundle.ps1 $ID }
