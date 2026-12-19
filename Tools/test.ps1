$ErrorActionPreference="Stop"
Set-Location "$PSScriptRoot\.."
& ./Tools/core.ps1 ALL_BUILD
if($LASTEXITCODE){exit $LASTEXITCODE}
foreach($test in 'check','feedback','residence','curtain','roofs','ordnance','airlink','routes','aviation','fleet','driving'){
    & "./.work/core/Release/$test.exe"
    if($LASTEXITCODE){exit $LASTEXITCODE}
}
& ./.work/core/Release/rounds.exe 100
exit $LASTEXITCODE
