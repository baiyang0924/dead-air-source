param([string]$Make='Damage')
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
& ./Tools/ue.ps1 Editor
if($LASTEXITCODE){exit $LASTEXITCODE}
& ./Tools/ue.ps1 $Make
exit $LASTEXITCODE
