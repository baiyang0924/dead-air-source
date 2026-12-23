param(
 [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_]{1,38}$')][string]$Id,
 [int]$Width=1600,[int]$Height=900,[string]$Game='',
 [string]$Engine='F:\UE5\UE_5.9\Engine',
 [ValidateSet('Home','Christmas','Gate','Dorm','Trail','Remembered')][string]$Entry='Home'
)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
$root=(Get-Location).Path
$profile=Join-Path $root "Runs\User_$Id"
$folder=Join-Path $profile 'Saved\NoelTravel'
$log=Join-Path $root "Runs\$Id.log"
if(Test-Path -LiteralPath $profile){throw 'Use a fresh test id'}
New-Item -ItemType Directory -Force -Path $profile | Out-Null
$flags=@('-NoelTravel','-RenderOffscreen','-Unattended','-Windowed',"-ResX=$Width","-ResY=$Height",'-NoVSync','-NoSplash','-NoSound','-NoP4','-NoLiveCoding','-NoScreenMessages','-NoSourceControl',"-UserDir=$profile","-abslog=$log",'-utf8output')
$walk=$Entry -in 'Gate','Dorm','Trail'
if($Entry -eq 'Remembered'){$flags+='-NoelSaved'}elseif($Entry -eq 'Home'){$flags+='-Everyday'}else{$flags+='-Christmas'}
if($walk){$flags+='-ZQWalk'}
if($Entry -eq 'Trail'){$flags+='-SnowTrail'}
if($Entry -eq 'Dorm'){$flags+='-Suite'}
if(!$Game){
    if($env:TF_ENGINE){$Engine=$env:TF_ENGINE}
    $Game="$Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
    $flags=@("$root\Game\TidefrontZQ.uproject",'-game','-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False')+$flags
}
function Invoke-ChristmasVisit([string[]]$LaunchFlags){
    $quoted=@($LaunchFlags|ForEach-Object{if($_ -match '\s'){'"'+$_+'"'}else{$_}})
    $process=Start-Process -FilePath $Game -WindowStyle Hidden -PassThru -ArgumentList $quoted
    if(!$process.WaitForExit(780000)){Stop-Process -InputObject $process; throw 'Travel check took over 13 minutes'}
    return $process.ExitCode
}
if($Entry -eq 'Remembered'){
    # Use two real processes with one fresh profile, with no forced season or prewritten .ini.
    $prime=@($flags|Where-Object{$_ -ne '-NoelSaved' -and $_ -notlike '-abslog=*'})+@('-NoelPrime',"-abslog=$root\Runs\Prime$Id.log")
    $code=Invoke-ChristmasVisit $prime
    if($code -or !(Test-Path -LiteralPath "$folder\primed.txt") -or (Get-Content "$folder\primed.txt" -Raw) -ne 'PASS'){
        if(Test-Path -LiteralPath "$folder\route.txt"){Get-Content "$folder\route.txt"}
        throw "Unable to choose Christmas before restarting. Exit $code"
    }
}
$code=Invoke-ChristmasVisit $flags
if(Test-Path -LiteralPath "$folder\route.txt"){Get-Content "$folder\route.txt"}
if($code -or !(Test-Path -LiteralPath "$folder\done.txt")){throw "Travel failed $code $log"}
$done=Get-Content -LiteralPath "$folder\done.txt" -Raw
$legs=7+[int]$walk
$count=14+[int]$walk
if($done -ne "legs=$legs failures=0"){throw $done}
if((Get-ChildItem "$folder\*.png" -File).Count -ne $count){throw 'Missing travel samples'}
if((Test-Path $log) -and (Select-String -Path $log -Pattern 'Failed to compile Material|Fatal error|Ensure condition failed|Set new viewmode: ShaderComplexity' -Quiet)){throw "Check Unreal log $log"}
Write-Output "$Id passed. $count samples at $folder"
