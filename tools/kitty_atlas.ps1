# Native-resolution patches for the head, bodice, brooch, braid, collar and wind-up toy.
param(
    [string]$Source = "$PSScriptRoot/../素材/园丁/异想Hello Kitty/视频参考",
    [string]$Destination = "$PSScriptRoot/../build/kitty.png"
)
$ErrorActionPreference = 'Stop'
$show = (Get-Item -LiteralPath "$Source/video_园丁奇珍时装-异想Hello K..._0.mp4").FullName
$solo = (Get-Item -LiteralPath "$Source/video_园丁三丽鸥联动单人素材（这个皮肤..._0.mp4").FullName
$Destination = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
[void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Destination))
# Row offsets are shared with kitty.inl. Never rescale the eye stitches.
$patches = @(
    @($solo,'13.3', '320:320:490:56'),
    @($solo,'3',    '320:432:480:288'),
    @($solo,'15',   '320:216:516:260'),
    @($solo,'41',   '320:320:610:66'),
    @($solo,'19',   '320:210:806:240'),
    @($show,'68.8', '320:320:570:88')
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
