param(
    [string]$Source = "$PSScriptRoot/../素材/园丁/初晴/视频参考",
    [string]$Destination = "$PSScriptRoot/../build/chuqing.png"
)
$ErrorActionPreference = 'Stop'
$show = (Get-Item -LiteralPath "$Source/video_初晴雨后，浓淡相宜。第五人格×杭..._0.mp4").FullName
$review = (Get-Item -LiteralPath "$Source/video_买不买初晴？一个视频帮你种草或拔..._0.mp4").FullName
$portrait = (Get-Item -LiteralPath "$Source/../造型参考/伞下正脸与草帽.png").FullName
$nose = (Get-Item -LiteralPath "$Source/../造型参考/伞下正脸与鼻尖.png").FullName
$Destination = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
[void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Destination))
# Native pixels throughout. No video decoder is needed at runtime.
$shots = @(
    @($show,'33.25','512:400:346:50'),   # portrait, eye centres at (186,246), (325,241)
    @($show,'55.95','256:440:564:264'),  # collar and front
    @($show,'63.7','256:440:316:280'),   # back
    @($show,'64.7','180:184:710:296'),   # embroidered hem
    @($show,'19.5','112:184:576:334'),   # handbag
    @($show,'55.95','124:184:508:316'),  # bell sleeve
    @($review,'156','96:184:586:96'),    # hat
    @($show,'35.25','512:320:390:110')   # right cheek, nose, mouth and jaw
)
$inputs = @()
$filters = @()
for ($i=0; $i -lt $shots.Count; ++$i) {
    $inputs += @('-ss',$shots[$i][1],'-threads','2','-i',$shots[$i][0])
    $filters += "[${i}:v]trim=end_frame=1,setpts=PTS-STARTPTS,crop=$($shots[$i][2]),format=rgb24[v$i]"
}
$inputs += @('-i',$nose,'-i',$portrait)
$filters += '[v7]crop=108:320:220:0[profile];[8:v]format=rgb24,pad=184:144:0:0[bridge];[9:v]format=rgb24,crop=184:176:74:58[portrait];[bridge][portrait]vstack[close]'
$inputs += @('-ss','44.02','-threads','2','-i',$show)
# The unobstructed nose from the hatless shot fits in the unused top left corner.
$filters += '[10:v]trim=end_frame=1,setpts=PTS-STARTPTS,crop=96:96:572:256,format=rgb24[tip];[v0][tip]overlay=0:0:format=rgb:shortest=1[face]'
# Unused space to the left of the profile and outside the right cheek.
# Keep the side portrait at x=220..327 and the existing paper UVs fixed.
$inputs += @('-ss','33.40','-threads','2','-i',$show,'-ss','34.80','-threads','2','-i',$show,'-ss','35.25','-threads','2','-i',$show)
$filters += '[11:v]trim=end_frame=1,setpts=PTS-STARTPTS,crop=220:208:498:444,format=rgb24[collar];[12:v]trim=end_frame=1,setpts=PTS-STARTPTS,crop=220:112:512:548,format=rgb24[flowers];[collar][flowers]vstack[front];[front][profile][close]hstack=inputs=3[d]'
$filters += '[13:v]trim=end_frame=1,setpts=PTS-STARTPTS,crop=120:202:390:436,format=rgb24[cuff];[face][cuff]overlay=392:100:format=rgb:shortest=1[head]'
$filters += '[v1][v2]hstack[b];[v3][v4][v5][v6]hstack=inputs=4[c];[head][b][c][d]vstack=inputs=4[skin]'
# Native-resolution parts of the painted scroll. Camera travel, mist,
# swallows, gold dust and the paper edge are animated by the renderer.
$paper = @(
    @('8.23','336:256:628:124'),  # profile and paper parasol
    @('8.13','176:166:576:444'),  # grip, cuffs and skirt above the parapet
    @('7.57','512:272:310:112'),  # distant hills and pagoda
    @('10.16','512:288:392:90'),  # stone bridge, railing, arch
    @('11.1','240:240:686:122'),  # return view
    @('10.16','272:240:236:128')  # willow
)
for ($i=0; $i -lt $paper.Count; ++$i) {
    $inputs += @('-ss',$paper[$i][0],'-threads','2','-i',$show)
    $filters += "[$($i+14):v]trim=end_frame=1,setpts=PTS-STARTPTS,crop=$($paper[$i][1]),format=rgb24[p$i]"
}
$filters += '[p1]pad=176:256:0:0[arm];[p0][arm]hstack[near];[p4][p5]hstack[far];[skin][near][p2][p3][far]vstack=inputs=5[atlas]'
& ffmpeg.exe -v error -y @inputs -filter_complex ($filters -join ';') -map '[atlas]' -frames:v 1 $Destination
if ($LASTEXITCODE -ne 0) {throw 'Chuqing atlas extraction failed.'}
