param([string]$Build='Build',[string]$Label='walk',[int]$Width=3840,[int]$Height=2160,[string]$Game='')
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
if ($Label -notmatch '^[a-zA-Z0-9_]{1,32}$' -or $Build -notmatch '^[a-zA-Z0-9_]+$'){throw 'Invalid name'}
if (!$Game){$Game=(Resolve-Path "Release/$Build/Windows/TidefrontZQ/Binaries/Win64/TidefrontZQ-Win64-Shipping.exe").Path}
if (Test-Path "Runs/User_$Label"){throw 'Choose a new tour label'}
$profile=(New-Item -ItemType Directory -Force "Runs/User_$Label").FullName
$dir=(New-Item -ItemType Directory -Force "$profile\Saved\Survey").FullName
# The same places as the in-game V preview and the additional south gate.
# Everything below changes only the capture camera, presentation and sky.
$avenue='21.704 66.25 1.74 22.933 88.100 4.001 83'
$views=@()
foreach($id in 0,8,9,4,6,1,7,5,3,2){
    $views+="walk$id $avenue $id 145 0 1"
}
$views+=@(
  'square -5 109 1.72 -8 202.4 26 72 0 145 0 1'
  'bank -113.32 47.04 1.858 -118.38 106.7 5.476 69.7 1 145 0 1'
  'court -67.67 356.72 1.815 104.2 354.11 10.16 57.15 2 145 0 1'
  'plaza 184.25 65.2 1.76 158 57 8.31 86 9 145 0 1'
  'aerial 19 -39.2 119.52 47 225 5.2 91 4 145 0 1'
  'entry 0 -33.63 1.67 0 0 6.11 91 0 145 0 1'
)
$views|Set-Content -LiteralPath "$dir\$Label.txt" -Encoding ascii
$flags=@('-ZQWalk','-ZQWeather',"-ZQCapture=$Label",'-Windowed',"-ResX=$Width","-ResY=$Height",'-RenderOffscreen','-NoVSync','-NoSound','-NoSplash','-Unattended','-NoScreenMessages',('-UserDir="'+$profile+'"'))
$job=Start-Process -FilePath $Game -WindowStyle Hidden -PassThru -Wait -ArgumentList $flags
if($job.ExitCode -or !(Test-Path -LiteralPath "$dir\$Label\finished.txt")){throw 'Tour did not finish'}
foreach($v in $views){
    $f="$dir\$Label\$($v.Split(' ')[0]).png"
    $head=Get-Content -LiteralPath $f -AsByteStream -TotalCount 24
    $w=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32([byte[]]$head,16))
    $h=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32([byte[]]$head,20))
    if($w -ne $Width -or $h -ne $Height){throw "Unexpected resolution $w x $h in $f"}
    Write-Output "$($v.Split(' ')[0]) $w x $h OK"
}
Write-Output 'CAPTURE PASS'

