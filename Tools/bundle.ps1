param([string]$Id='Build',[switch]$Promote)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
if($Id -notmatch '^[a-zA-Z0-9_]+$'){throw "Invalid name"}
$package="Release\$Id\Windows"
if(!(Test-Path -LiteralPath "$package\TidefrontZQ.exe")){throw "Package the game first"}
$notices=New-Item -ItemType Directory -Force -Path "$package\Notices"
$files=@{
    'Art\origin\LICENSE'='3d-fps-MIT.txt'
    'Art\origin\operation-LICENSE'='operation-steel-tide-MIT.txt'
    'Art\origin\dannzjs\license.txt'='dannzjs.txt'
    'Art\LICENSE.txt'='vinish.txt'
    'Game\Content\Type\NotoSansSC-OFL.txt'='NotoSansSC-OFL.txt'
    'Game\Content\Type\NotoSerifSC-OFL.txt'='NotoSerifSC-OFL.txt'
    'Art\origin\Weather13.txt'='中侨校园原始建模资料.txt'
}
foreach($key in $files.Keys){
    Copy-Item -LiteralPath $key -Destination (Join-Path $notices.FullName $files[$key]) -Force
}
Copy-Item -LiteralPath CREDITS.txt -Destination "$package\CREDITS.txt" -Force
Copy-Item -LiteralPath Docs\快速开始.txt -Destination "$package\请先阅读.txt" -Force
Copy-Item -LiteralPath Docs\免费声明.txt -Destination "$package\免费声明.txt" -Force
$commands=[ordered]@{
    '启动游戏'=''
    '失频地带'=''
    '单人离线'='-LocalPlay'
    '创建局域网房间'='-CreateLan'
    '加入局域网房间'='-LocalNetwork'
    '校园漫游'='-ZQWalk'
    '圣诞中侨'='-Christmas'
    '圣诞漫游'='-ZQWalk -Christmas'
    '圣诞夜游'='-ZQWalk -Christmas -SnowTrail'
    '圣诞宿舍'='-ZQWalk -Christmas -Suite'
    '普通中侨'='-Everyday'
    '智慧宿舍'='-ZQWalk -Suite'
    '破坏演示'='-Screening'
}
foreach($entry in $commands.GetEnumerator()){
    foreach($folder in @($package,'.')){
        if($folder -eq '.' -and !$Promote){continue}
        $leaf=if($folder -eq '.'){"$package\"}else{''}
        $argsExtra=$entry.Value
        $content=@"
@echo off
setlocal
cd /d "%~dp0$leaf"
if not exist "TidefrontZQ.exe" (
  echo Please extract the entire Windows game folder first.
  pause
  exit /b 1
)
start "" "TidefrontZQ.exe" $argsExtra
"@
        [System.IO.File]::WriteAllText((Join-Path (Resolve-Path $folder).Path ($entry.Key+'.cmd')),($content -replace "\r?\n","`r`n")+"`r`n",[Text.Encoding]::ASCII)
    }
}
Write-Output "Ready $package\TidefrontZQ.exe"
