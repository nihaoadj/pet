# The two reference videos have constant 30 fps. Coordinates are measured
# before any resampling, starting at frame zero. Keep only the UV patches.
param([string]$Destination = (Join-Path $PSScriptRoot '../build/tulip.png'))
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$src=Join-Path $root '素材/园丁/郁金香之梦/视频参考/video_【第五人格】园丁「艾玛·伍兹」~..._0.mp4'
if ((Get-FileHash -Algorithm SHA256 -LiteralPath $src).Hash -ne '7FB0AA9672CD0089E7084DCDAC734B7452B7088CF8A50D2185045BB69AF37129') {
    throw 'Tulip Dream video does not match the source manifest'
}
# Keep the large face and neckline in their original coordinates. Pack the
# basket, bud, back lacing and skirt in the unused spaces around them.
$filter=@(
    "[0:v]split=5[f][s][b][c][p]"
    "[f]select=eq(n\,1260),setpts=PTS-STARTPTS,crop=720:1060:0:184,pad=720:1920:0:184[base]"
    "[s]select=eq(n\,1320),setpts=PTS-STARTPTS,crop=496:656:82:288[skirt]"
    "[b]select=eq(n\,1380),setpts=PTS-STARTPTS,crop=122:320:154:440[back]"
    "[c]select=eq(n\,600),setpts=PTS-STARTPTS,crop=150:80:440:370[basket]"
    "[p]select=eq(n\,413),setpts=PTS-STARTPTS,crop=122:166:108:458[petal]"
    "[base][skirt]overlay=82:1248:eof_action=repeat[a]"
    "[a][back]overlay=0:440:eof_action=repeat[d]"
    "[d][basket]overlay=440:0:eof_action=repeat[e]"
    "[e][petal]overlay=584:960:eof_action=repeat,unsharp=5:5:0.48,format=rgb24"
) -join ';'
& ffmpeg -v error -y -i $src -filter_complex $filter -frames:v 1 -update 1 $Destination
if($LASTEXITCODE){throw "Unable to create $Destination"}
