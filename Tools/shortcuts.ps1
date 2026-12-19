param([string]$Build='Build',[string]$Prefix=('start'+(Get-Date -Format 'yyMMddHHmmss')+'_'),[string]$Folder='')
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
if($Build -notmatch '^[A-Za-z0-9_]+$' -or $Prefix -notmatch '^[A-Za-z0-9_]{1,26}$'){throw 'Invalid build or prefix'}
if(!$Folder){$Folder="Release/$Build/Windows"}
$game=(Resolve-Path -LiteralPath "$Folder/TidefrontZQ.exe").Path
$entries=@(
 @('启动游戏','','menu',0),
 @('破坏演示','-Screening','screening',5),
 @('单人离线','-LocalPlay','local',4),
 @('创建局域网房间','-CreateLan','host',1),
 @('加入局域网房间','-LocalNetwork','rooms',2)
)
if((Test-Path -LiteralPath "$Folder/失频地带.cmd") -and (Get-Content -LiteralPath "$Folder/失频地带.cmd" -Raw) -ne (Get-Content -LiteralPath "$Folder/启动游戏.cmd" -Raw)){throw 'Title and default launchers differ'}
foreach($item in $entries){
  $name,$flag,$case,$page=$item
  $raw=(Get-Content -LiteralPath "$Folder/$name.cmd" -Raw).Trim()
  if(!$raw.EndsWith(('start "" "TidefrontZQ.exe" '+$flag).Trim())){throw "Unexpected launcher $name"}
  $tag=$Prefix+$case
  if(Test-Path "Runs/User_$tag"){throw 'Choose another prefix'}
  & ./Tools/proof.ps1 $tag scene 1280 720 -Game $game -More $flag
  if($LASTEXITCODE){throw "Test failed $name"}
  $line=Select-String -LiteralPath "Runs/User_$tag/Saved/FieldQA/$tag/test.txt" -Pattern '\s01-title\s'
  if(!$line -or $line.Line -notmatch "page=$page "){throw "Wrong initial page $case"}
  Write-Output "$case initial screen $page PASS"
}
if((Get-Content -LiteralPath "$Folder/校园漫游.cmd" -Raw).Trim() -notlike '*"TidefrontZQ.exe" -ZQWalk'){throw 'Wrong tour switch'}
if((Get-Content -LiteralPath "$Folder/智慧宿舍.cmd" -Raw).Trim() -notlike '*"TidefrontZQ.exe" -ZQWalk -Suite'){throw 'Wrong suite switch'}
Write-Output 'SHORTCUTS PASS'
