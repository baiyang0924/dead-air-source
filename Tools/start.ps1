param([Parameter(Mandatory)][string]$Name,[Parameter(Mandatory)][string]$File,[Parameter(ValueFromRemainingArguments)][string[]]$ArgsList)
$ErrorActionPreference="Stop"
Set-Location "$PSScriptRoot\.."
New-Item -ItemType Directory -Force -Path 'Runs' | Out-Null
$p=Start-Process -FilePath $File -ArgumentList $ArgsList -WorkingDirectory (Get-Location).Path -WindowStyle Hidden -PassThru -RedirectStandardOutput "Runs\$Name.txt" -RedirectStandardError "Runs\$Name.err"
$p.Id | Set-Content "Runs\$Name.pid"
Write-Output "Running $Name (PID $($p.Id))"
