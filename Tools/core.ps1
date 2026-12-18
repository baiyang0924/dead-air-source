param([string]$Target='ALL_BUILD')
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
cmake -S . -B .work/core -G 'Visual Studio 17 2022' -A x64
if($LASTEXITCODE){exit $LASTEXITCODE}
cmake --build .work/core --config Release --target $Target --parallel 6
exit $LASTEXITCODE

