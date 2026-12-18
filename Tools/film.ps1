param(
  [Parameter(Mandatory)][string]$Id,
  [ValidateSet('season','reel')][string]$Kind='reel',
  [string]$Root='',
  [string]$Python='.\.work\env\Scripts\python.exe',
  [string]$Destination='Docs\实机演示',
  [int]$CRF=17
)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
if(!$Root){$Root="Runs\User_$Id\Saved\FieldQA\$Id"}
if(!(Test-Path -LiteralPath "$Root\finished.txt")){throw "Missing completion record $Root"}
$line=if($Kind -eq 'season'){'迎新大道 · 十种天气'}else{'失频地带 · 中侨校区'}
$count=if($Kind -eq 'season'){1500}else{2160}
if((Get-ChildItem -LiteralPath $Root -Filter 'f*.png').Count -ne $count){throw "Incomplete frame sequence"}
if(!(Test-Path -LiteralPath $Python)){$Python='python'}
& $Python Tools/check_frames.py "$Root"
if($LASTEXITCODE){throw "Frame verification failed"}
$dest=(New-Item -ItemType Directory -Path $Destination -Force).FullName
$work="$dest\$line.mp4"
$fade=$count/30-1
$ramps="aformat=sample_fmts=fltp,afade=t=in:d=0.53,afade=t=out:st=$($fade):d=1"
# One fixed gain for the entire clip. Preserve spatial balance and the weather dynamics.
$measure=& ffmpeg -hide_banner -nostdin -v info -f s16le -ar 32000 -ac 2 -i "$Root\sound.s16" -af "$ramps,ebur128=peak=true:framelog=verbose" -f null - 2>&1 |Out-String
if($LASTEXITCODE -or $measure -notmatch 'I:\s+(-?[0-9]+[.][0-9]+) LUFS'){throw 'Cannot measure integrated loudness'}
$integrated=[double]$Matches[1]
if($measure -notmatch 'Peak:\s+(-?[0-9]+[.][0-9]+) dBFS'){throw 'Cannot measure peak'}
$peak=[double]$Matches[1]
$gain=[math]::Round([math]::Min(-20.-$integrated,-3.5-$peak),1)
Write-Output "Audio integrated $integrated LUFS, true peak $peak dBFS, gain $gain dB"
$audio="$ramps,volume=$($gain)dB"
$video="scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p"
& ffmpeg -v error -nostdin -y -framerate 30 -i "$Root\f%05d.png" -f s16le -ar 32000 -ac 2 -i "$Root\sound.s16" -map 0:v:0 -map 1:a:0 -vf $video -c:v libx264 -threads 12 -preset medium -crf $CRF -colorspace bt709 -color_primaries bt709 -color_trc bt709 -af $audio -c:a aac -ar 48000 -b:a 192k -metadata "title=$line" -movflags +faststart $work
if($LASTEXITCODE){throw 'Encode failed'}
$media=& ffprobe -v error -show_entries "stream=codec_name,nb_frames,width,height,channels,duration,avg_frame_rate,sample_rate" -of json $work|ConvertFrom-Json
$v=$media.streams[0]
$a=$media.streams[1]
if($v.codec_name -ne 'h264' -or $v.nb_frames -ne $count -or $v.avg_frame_rate -ne '30/1' -or $a.codec_name -ne 'aac' -or $a.channels -ne 2 -or $a.sample_rate -ne 48000 -or [math]::Abs([double]$a.duration-$count/30) -gt .034){throw "Invalid A/V streams"}
& ffmpeg -nostdin -v error -xerror -i $work -map 0 -f null -
if($LASTEXITCODE){throw "Verify decode failed"}
Write-Output ($media|ConvertTo-Json -Depth 5)
Get-FileHash -Algorithm SHA256 -LiteralPath $work

