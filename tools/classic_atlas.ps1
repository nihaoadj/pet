# Frame positions refer to the New comparison or to its solo close-up.
param(
    [string]$Source = "$PSScriptRoot/../素材/园丁/经典/视频参考/主参考/video_服饰优化不错！就是脸模转变有些大..._0.mp4",
    [string]$Destination = "$PSScriptRoot/../build/classic.png"
)
$ErrorActionPreference = 'Stop'
$video = (Get-Item -LiteralPath $Source).FullName
$ffmpeg = (Get-Command ffmpeg.exe).Source
$Destination = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
[void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Destination))
# Keep the original pixel scale. The second row pairs the profile with
# the rear straw weave and the running expression. See classic.inl.
$patches = @(
    @('38',    '448:400:428:64',  'portrait'),
    @('34',    '224:256:976:224', 'profile'),
    @('18',    '224:136:842:130', 'straw'),
    @('54',    '224:120:830:248', 'smile'),
    @('13.15', '448:352:744:314', 'clothes')
)
$inputs = @()
$filters = @()
for ($i = 0; $i -lt $patches.Count; $i++) {
    $inputs += @('-ss', $patches[$i][0], '-threads', '2', '-i', $video)
    $filters += "[${i}:v]trim=end_frame=1,setpts=PTS-STARTPTS,crop=$($patches[$i][1]),format=rgb24[$($patches[$i][2])]"
}
$filters += '[straw][smile]vstack=inputs=2[right]'
$filters += '[profile][right]hstack=inputs=2[middle]'
$filters += '[portrait][middle][clothes]vstack=inputs=3[atlas]'
& $ffmpeg -v error -y @inputs -filter_complex ($filters -join ';') -map '[atlas]' -frames:v 1 $Destination
if ($LASTEXITCODE -ne 0) { throw 'Could not extract the Classic texture atlas.' }
