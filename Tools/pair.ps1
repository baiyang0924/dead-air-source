param([string]$Label='pair',[string]$Game='',[switch]$Compile)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
if($Label -notmatch '^[a-zA-Z0-9_]{1,35}$'){throw 'Invalid label'}
if ($Compile){& ./Tools/ue.ps1 Editor;if($LASTEXITCODE){exit $LASTEXITCODE}}
New-Item -ItemType Directory -Force -Path 'Runs' | Out-Null
$begin=[datetime]::UtcNow.AddMilliseconds(-500)
$clients=@()
foreach ($mode in @('host','peer')){
    $id=$Label+'_'+$mode
    $params=@('-NoProfile','-File','Tools/proof.ps1',$id,$mode,1280,720)
    if($Game){$params+='-Game';$params+=('"'+(Resolve-Path -LiteralPath $Game).Path+'"')}
    $clients+=Start-Process pwsh -ArgumentList $params -WindowStyle Hidden -PassThru -RedirectStandardOutput "Runs/$id.txt" -RedirectStandardError "Runs/$id.err"
    if($mode -eq 'host'){
        $info=if($Game){"Runs/User_$id/Saved/FieldQA/$id/test.txt"}else{"Game/Saved/FieldQA/$id/test.txt"}
        $limit=(Get-Date).AddSeconds(95)
        while((Get-Date) -lt $limit -and !$clients[0].HasExited){
            if((Test-Path $info) -and (Get-Item -LiteralPath $info).LastWriteTimeUtc -ge $begin -and (Select-String -LiteralPath $info -SimpleMatch 'rain-before-join' -Quiet)){break}
            Start-Sleep -Milliseconds 300
        }
    }
}
foreach($c in $clients){$c.WaitForExit(); if($c.ExitCode -ne 0){throw "Game exited $($c.ExitCode)"}}
$keys=@('rain-joined','after-rain','snow','host-rain','resumed-weather','whiteout','restarted')
$digests=@{}
$roofs=@{}
$fixtures=@{}
foreach($mode in @('host','peer')){
    $id=$Label+'_'+$mode
    $file=if($Game){"Runs/User_$id/Saved/FieldQA/$id/test.txt"}else{"Game/Saved/FieldQA/$id/test.txt"}
    $lines=Get-Content $file
    if($lines -match 'timed-out|lost-connection|host-error|missing=[1-9]|errors=[1-9]'){throw "Invalid test. See $file"}
    foreach($key in $keys){
        $item=$lines | Where-Object {$_ -match "\s$key\s"}
        if(!$item -or $item -notmatch 'digest=([a-f0-9]+)'){throw "Missing state '$key' in $file"}
        $sig=$Matches[1]
        if($mode -eq 'host'){$digests[$key]=$sig}else{if($sig -ne $digests[$key]){throw "Mismatch '$key' in $file"}}
        if($item -notmatch 'roofsum=([a-f0-9]+)'){throw "Missing shelter state"}
        $sum=$Matches[1]
        if($mode -eq 'host'){$roofs[$key]=$sum}elseif($sum -ne $roofs[$key]){throw "Weather shelter mismatch during $key"}
        if($key -ne 'restarted' -and $item -notmatch 'shelter=[1-9]'){throw "No exposed roof"}
        if($key -eq 'restarted' -and ($item -notmatch 'shelter=0' -or $sum -eq $roofs['rain-joined'])){throw "Shelter reset failed"}
        if($item -notmatch 'removed=(\d+)'){throw "Missing fixture count"}
        $count=[int]$Matches[1]
        if($key -eq 'rain-joined' -and $count -lt 2){throw "No baseline prop damage"}
        if($key -eq 'after-rain' -and $count -lt ($fixtures['rain-joined']+2)){throw "Live prop damage missing"}
        if($key -eq 'restarted' -and $count -ne 0){throw "Prop reset failed"}
        if($mode -eq 'host'){$fixtures[$key]=$count}elseif($fixtures[$key] -ne $count){throw "Prop visibility mismatch at $key"}
        Write-Output "$mode $key $sig roof $sum removed $count"
        if($item -notmatch 'flags=22/22'){throw "Welcome mismatch"}
        if($key -eq 'rain-joined' -and $item -notmatch 'sky=8 rain=1'){throw "No rain"}
        if($key -eq 'after-rain' -and $item -notmatch 'sky=9 rain=0'){throw "No sunbreak"}
        if($key -eq 'snow' -and $item -notmatch 'sky=5 rain=0 snow=1'){throw "No snow"}
        if($key -eq 'host-rain' -and $item -notmatch 'sky=8 rain=1 snow=0 .*modeSky=8 '){throw "Manual switch failed"}
        if($key -eq 'resumed-weather' -and $item -notmatch 'sky=9 rain=0 .*modeSky=10 pace=2 epoch=[1-9]'){throw "Automatic switch failed"}
        if($key -eq 'whiteout' -and ($item -notmatch 'sets=47 swept=5[0-9]{5} white=[1-9][0-9]+ volume=1 ')){throw "Finale did not replicate"}
        if($key -eq 'restarted' -and $item -notmatch 'sets=0 swept=0 white=-1 volume=0 '){throw 'Old scene survived a restart'}
        if($key -eq 'restarted' -and $item -notmatch 'pace=1 epoch=-1'){throw "Rule reset failed"}
        if($key -eq 'restarted' -and $item -notmatch 'holes=0 .*sky=0'){throw "Reset failed"}
    }
}
Write-Output "LAN PASS"
