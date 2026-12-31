# Register the new reference shots to the existing 320-wide costume atlas.
param(
    [string]$Source = "$PSScriptRoot/../素材/园丁/异想Hello Kitty/视频参考",
    [string]$Destination = "$PSScriptRoot/../build/kitty.png"
)
$ErrorActionPreference = 'Stop'
$show = (Get-Item -LiteralPath "$Source/video_【第五人格】园丁与Helloki..._0.mp4").FullName
$main = (Get-Item -LiteralPath "$Source/video_Hello Kitty和美乐蒂怎..._0.mp4").FullName
$Destination = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
[void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Destination))
# Row offsets are shared with kitty.inl. At 6.38 the eyes are level
# and both cheeks are clear. The 10 s turntable shows front and back.
$patches = @(
    @($main,'6.38', '166:166:338:52,scale=320:320:flags=lanczos'),
    @($main,'10',   '320:432:108:186'),
    @($main,'10',   '160:108:192:212,scale=320:216:flags=lanczos'),
    @($main,'10',   '160:160:680:70,scale=320:320:flags=lanczos'),
    @($main,'10',   '160:106:690:210,scale=320:210:flags=lanczos'),
    @($show,'11.835','320:320:12:788')
)
$inputs = @()
$filter = @()
$stack = ''
for ($i=0; $i -lt $patches.Count; $i++) {
    $patch = $patches[$i]
    $inputs += @('-ss', $patch[1], '-threads', '2', '-i', $patch[0])
    $filter += "[${i}:v]trim=end_frame=1,setpts=PTS-STARTPTS,crop=$($patch[2]),format=rgb24[p$i]"
    $stack += "[p$i]"
}
$filter += "${stack}vstack=inputs=$($patches.Count)[atlas]"
& ffmpeg.exe -v error -y @inputs -filter_complex ($filter -join ';') -map '[atlas]' -frames:v 1 $Destination
if ($LASTEXITCODE -ne 0) { throw 'Could not build the Kitty texture atlas.' }
