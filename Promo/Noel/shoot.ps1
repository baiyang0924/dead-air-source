param(
 [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_]{1,38}$')][string]$Id,
 [int]$Width=720,[int]$Height=1280,[int]$Rate=60,[string]$Game='',
 [string]$Engine='F:\UE5\UE_5.9\Engine',[switch]$High
)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\..\.."
$root=(Get-Location).Path
$profile=Join-Path $root "Runs\User_$Id"
$dir=Join-Path $profile 'Saved\Noel'
if(!(Test-Path -LiteralPath "$dir\camera.txt") -or (Test-Path -LiteralPath "$dir\done.txt")){throw "Check id and camera sheet $dir"}
# A packaged game may time-slice its reflections even for an offscreen shoot.
# Give the indirect lighting time to settle while holding the first frame.
# This does not insert extra pictures or change the music/camera clock.
if($Game -or !$High){
    $camera=Join-Path $dir 'camera.txt'
    $sheet=@(Get-Content -LiteralPath $camera)
    $ordinary=$false
    $adjusted=0
    for($i=0;$i -lt $sheet.Count;$i++){
        $fields=$sheet[$i] -split '\s+'
        $day=$fields[-1] -eq 'Ordinary'
        if($ordinary -ne $day){
            $hold=if($day){166}else{350}
            if([int]$fields[1] -lt $hold){
                $fields[1]=$hold
                $sheet[$i]=$fields -join ' '
                $adjusted++
            }
            $ordinary=$day
        }
    }
    if($adjusted){
        $original=Join-Path $dir 'camera.initial.txt'
        if(!(Test-Path -LiteralPath $original)){Copy-Item -LiteralPath $camera -Destination $original}
        Set-Content -LiteralPath $camera -Value $sheet -Encoding ascii
        Write-Output "Allowing extra time for indirect lighting at $adjusted cuts"
    }
}
$flags=@('-ZQWalk','-Christmas','-NoelTake',"-NoelRate=$Rate",'-RenderOffscreen','-Unattended','-Windowed',"-ResX=$Width","-ResY=$Height",'-NoVSync','-NoSplash','-NoSound','-NoP4','-NoLiveCoding','-NoScreenMessages','-NoSourceControl',"-UserDir=$profile","-abslog=$root\Runs\$Id.log",'-utf8output')
if($High){
    $flags+=@('-ini:Engine:[SystemSettings]:r.SkyLight.RealTimeReflectionCapture.TimeSlice=0','-ini:Engine:[SystemSettings]:r.Tonemapper.Sharpen=0.22','-ini:Engine:[SystemSettings]:r.MotionBlurQuality=4','-ini:Engine:[SystemSettings]:r.DepthOfFieldQuality=3','-ini:Engine:[SystemSettings]:r.BloomQuality=5')
}
if(!$Game){
    if($env:TF_ENGINE){$Engine=$env:TF_ENGINE}
    $Game="$Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
    $flags=@("$root\Game\TidefrontZQ.uproject",'-game','-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False')+$flags
}
$quoted=@($flags|ForEach-Object{if($_ -match '\s'){'"'+$_+'"'}else{$_}})
$p=Start-Process -FilePath $Game -WindowStyle Hidden -PassThru -ArgumentList $quoted
$p.Id | Set-Content -LiteralPath "Runs\$Id.pid"
$clock=[Diagnostics.Stopwatch]::StartNew()
$old=-1
$age=0
while(!$p.WaitForExit(15000)){
    $count=(Get-ChildItem "$dir\*.png" -File).Count
    if($count -ne $old){$old=$count;$age=$clock.Elapsed.TotalSeconds;Write-Output "$Id  $count exposures  $($clock.Elapsed)"}
    if($clock.Elapsed.TotalSeconds-$age -gt 560){Stop-Process -InputObject $p;throw 'No new exposure in 560 seconds'}
}
if($p.ExitCode){throw "Camera run failed $($p.ExitCode)"}
if(!(Test-Path "$dir\done.txt")){throw "Take did not finish $dir"}
$frames=Get-Content "$dir\camera.txt"
$summary=Get-Content -LiteralPath "$dir\done.txt" -Raw
Write-Output $summary
if($summary -notmatch "^frames=$($frames.Count) props=[1-9]\d* balconies=[1-9]\d* missing=0$"){throw 'Incomplete holiday assets or camera list'}
if($frames.Count -ne (Get-ChildItem "$dir\*.png" -File).Count){throw 'Missing exposures'}
if((Test-Path -LiteralPath "Runs\$Id.log") -and (Select-String -LiteralPath "Runs\$Id.log" -Pattern 'Failed to compile Material|Ensure condition failed|Fatal error' -Quiet)){throw 'Check UE log'}
Write-Output "Finished in $($clock.Elapsed) at $dir"
