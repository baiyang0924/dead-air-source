param([string]$Label='suitetest',[switch]$Portal,[string]$Game='',[int]$Width=1440,[int]$Height=810,[string]$Engine='F:\UE5\UE_5.9\Engine')
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
if($Label -notmatch '^[A-Za-z0-9_]{1,40}$'){throw 'Invalid label'}
if(Test-Path "Runs/User_$Label"){throw 'Choose a new walk label'}
$root=(Get-Location).Path
$profile=(New-Item -ItemType Directory -Force "Runs/User_$Label").FullName
$dir="$profile\Saved\SuiteCheck"
$flags=@('-ZQWalk','-Suite','-SuiteTest','-RenderOffscreen','-Unattended','-Windowed',"-ResX=$Width","-ResY=$Height",'-NoVSync','-NoSplash','-NoSound','-NoP4','-NoLiveCoding','-NoScreenMessages',"-UserDir=$profile","-abslog=$root\Runs\$Label.log")
if($Portal){$flags=@($flags|Where-Object{$_ -notin '-Suite','-ZQWalk'})+'-SuitePortalTest'}
if(!$Game){
    if($env:TF_ENGINE -and !$PSBoundParameters.ContainsKey('Engine')){$Engine=$env:TF_ENGINE}
    $Game="$Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
    $flags=@("$root\Game\TidefrontZQ.uproject",'-game','-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False')+$flags
}
$quoted=@($flags|ForEach-Object{if($_ -match '\s'){'"'+$_+'"'}else{$_}})
$p=Start-Process -FilePath $Game -WindowStyle Hidden -PassThru -ArgumentList $quoted
if(!$p.WaitForExit(300000)){Stop-Process -InputObject $p;throw 'Walk test timed out'}
if($p.ExitCode){throw "Walk failed $($p.ExitCode)"}
$mark=Get-Content "$dir\finished.txt" -Raw
if($mark -notmatch '^PASS '){throw $mark}
foreach($name in '01_lock','02_open','03_mirror','04_desks','05_balcony','06_weather','07_return','08_closed'){
    $head=Get-Content -LiteralPath "$dir\$name.png" -AsByteStream -TotalCount 24
    $w=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32([byte[]]$head,16))
    $h=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32([byte[]]$head,20))
    if($w -ne $Width -or $h -ne $Height){throw "Unexpected resolution $w x $h in $name"}
    Write-Output "$name $w x $h OK"
}
if($Portal -and (Get-Content "$dir\portal.txt" -Raw) -ne 'PASS'){throw 'Portal return failed'}
Write-Output $mark
exit 0
