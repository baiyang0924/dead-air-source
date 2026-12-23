param([string]$Id='scene',[string]$Kind='scene',[int]$Width=1440,[int]$Height=810,[string]$Game='',[switch]$Compile,[switch]$Sheet,[switch]$FullSky,[switch]$Sound,[string]$Engine='F:\UE5\UE_5.9\Engine',[string]$More='')
Set-Location "$PSScriptRoot\.."
$ErrorActionPreference="Stop"
if($Id -notmatch '^[A-Za-z0-9_]{1,40}$' -or $Kind -notmatch '^[A-Za-z0-9_]+$'){throw "Invalid test name. Use up to 40 letters, digits or underscores."}
$begin=[datetime]::UtcNow.AddMilliseconds(-500)
$base=(Get-Location).Path
if($env:TF_ENGINE -and !$PSBoundParameters.ContainsKey('Engine')){$Engine=$env:TF_ENGINE}
New-Item -ItemType Directory -Force -Path 'Runs' | Out-Null
if($Compile){& .\Tools\ue.ps1 Editor;if($LASTEXITCODE){exit $LASTEXITCODE}}
$folder="$base\Game\Saved\FieldQA\$Id"
$log="$base\Runs\$Id.log"
$flags=@("-FieldProof=$Kind","-FieldID=$Id","-Windowed","-ResX=$Width","-ResY=$Height","-RenderOffscreen","-NoVSync","-nosplash","-unattended","-NoP4","-NoLiveCoding","-NoSourceControl","-NoScreenMessages","-abslog=$log","-UTF8Output","-stdout")
if($Sheet){$flags+='-FieldSheet'}
if($FullSky){$flags+='-ini:Engine:[SystemSettings]:r.SkyLight.RealTimeReflectionCapture.TimeSlice=0'}
if(!$Sound){$flags+='-nosound'}
$flags+=@($More.Split(' ')|Where-Object {$_.Length})
if(!$Game){
 $flags+=@("-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
 & "$Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$base\Game\TidefrontZQ.uproject" -game @flags *> "$base\Runs\$Id.console"
 $rc=$LASTEXITCODE
}else{
 $flags+="-UserDir=$base\Runs\User_$Id"
 $folder="$base\Runs\User_$Id\Saved\FieldQA\$Id"
 $quoted=@($flags | ForEach-Object {if($_ -match '\s'){'"'+$_+'"'}else{$_}})
 $p=Start-Process -FilePath $Game -WindowStyle Hidden -ArgumentList $quoted -Wait -PassThru
 $rc=$p.ExitCode
}
if(Test-Path "$folder\test.txt"){Get-Content "$folder\test.txt" -Tail 15}
if(Test-Path $log){Select-String -LiteralPath $log -Pattern 'Error:|Failed to compile Material|Fatal error|Ensure condition failed'|Select-Object -First 12 -ExpandProperty Line}
if((Test-Path $log) -and (Select-String -Path $log -Pattern 'Failed to compile Material|Fatal error|Ensure condition failed' -Quiet)){$rc=10}
$flagPattern=if($Kind -eq 'christmas'){'flags=(?!22/22|0/22)'}else{'flags=(?!22/22)'}
if((Test-Path "$folder\test.txt") -and (Select-String -LiteralPath "$folder\test.txt" -Pattern ("FAIL |failed=[1-9]|missing=[1-9]|errors=[1-9]|timed-out|"+$flagPattern) -Quiet)){Write-Output 'Failed validation';$rc=13}
if(!(Test-Path "$folder\finished.txt")){Write-Output "No completion in $folder";exit 8}
foreach($name in 'test.txt','finished.txt'){
 if(!(Test-Path -LiteralPath "$folder\$name") -or (Get-Item -LiteralPath "$folder\$name").LastWriteTimeUtc -lt $begin){Write-Output "No fresh $name from this launch";exit 9}
}
Write-Output "Test finished, exit $rc"
exit $rc

