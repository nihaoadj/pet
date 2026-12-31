# Rebuild the native-resolution texture patches from the user's 720p clip.
param(
    [string]$Source = "$PSScriptRoot/../素材/园丁/宁芙奖/视频参考/video_长夏永不凋落！园丁宁芙奖金皮完美..._0.mp4",
    [string]$Destination = "$PSScriptRoot/../build/nymph.png"
)
$ErrorActionPreference = 'Stop'
$video = (Get-Item -LiteralPath $Source).FullName
$ffmpeg = (Get-Command ffmpeg.exe).Source
$Destination = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
[void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Destination))
# Times and crop rectangles, in the same order as Model's UV offsets.
$sections = @(
    @('22.233', '272:280:324:64'),  # braid, laurel, eyes
    @('15.933', '272:116:324:336'), # cheeks and mouth
    @('15.6',   '272:248:390:390'), # embroidered bodice
    @('7.05',   '272:256:344:288'), # pleats
    @('5.7',    '272:152:262:46'),  # rear knot
    @('26',     '272:312:326:62')   # side braid and floral ornaments
)
$inputs = @()
$filters = @()
$labels = ''
for ($i = 0; $i -lt $sections.Count; $i++) {
    $inputs += @('-ss', $sections[$i][0], '-threads', '2', '-i', $video)
    $filters += "[${i}:v]trim=end_frame=1,setpts=PTS-STARTPTS,crop=$($sections[$i][1]),format=rgb24[p$i]"
    $labels += "[p$i]"
}
$filters += "${labels}vstack=inputs=$($sections.Count)[atlas]"
& $ffmpeg -v error -y @inputs -filter_complex ($filters -join ';') -map '[atlas]' -frames:v 1 $Destination
if ($LASTEXITCODE -ne 0) { throw 'Could not extract the Nymph texture atlas.' }
