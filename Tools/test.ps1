$ErrorActionPreference="Stop"
Set-Location "$PSScriptRoot\.."
& ./Tools/core.ps1 ALL_BUILD
if($LASTEXITCODE){exit $LASTEXITCODE}
& ./.work/core/Release/check.exe
if($LASTEXITCODE){exit $LASTEXITCODE}
& ./.work/core/Release/rounds.exe 100
exit $LASTEXITCODE

