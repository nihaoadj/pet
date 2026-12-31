# Independent views of the optimized head, jewelry, dress, train and bag.
param(
    [string]$Source = "$PSScriptRoot/../素材/园丁/维丽斯/视频参考",
    [string]$Destination = "$PSScriptRoot/../build/wilis.png"
)
$ErrorActionPreference = 'Stop'
$review = (Get-Item -LiteralPath "$Source/video_【园丁二限测评】约4分钟全方位超..._0.mp4").FullName
$update = (Get-Item -LiteralPath "$Source/video_脸模优化了！裙身碎钻璀璨夺目！园..._0 (1).mp4").FullName
$Destination = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
[void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Destination))
# Y offsets match the UVs in wilis.inl. Retain the native video sample spacing.
$shots = @(
    @($update,'130',  '416:416:774:188'),
    @($update,'126.5','416:416:864:188'),
    @($review,'125.5','416:180:412:0'),
    @($review,'83',   '416:560:412:34'),
    @($review,'95',   '416:280:412:80'),
    @($review,'141',  '416:240:412:362')
)
$sources = @()
$filters = @()
$labels = ''
for ($i=0; $i -lt $shots.Count; ++$i) {
    $sources += @('-ss',$shots[$i][1],'-threads','2','-i',$shots[$i][0])
    $filters += "[${i}:v]trim=end_frame=1,setpts=PTS-STARTPTS,crop=$($shots[$i][2]),format=rgb24[v$i]"
    $labels += "[v$i]"
}
$filters += "${labels}vstack=inputs=$($shots.Count)[atlas]"
& ffmpeg.exe -v error -y @sources -filter_complex ($filters -join ';') -map '[atlas]' -frames:v 1 $Destination
if ($LASTEXITCODE -ne 0) {throw 'Could not extract the Wilis texture atlas.'}
