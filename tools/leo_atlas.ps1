# Keep the fabric, stitching, worn leather and forearm scars in their
# original UV space. The mask, fingers, shoes and shark are separate meshes.
param([string]$Destination = (Join-Path $PSScriptRoot '../build/leo.png'))
$ErrorActionPreference='Stop'
$src=Join-Path $PSScriptRoot '../素材/厂长/经典/视频参考/厂长与园丁双人互动动作展示.mp4'
if ((Get-FileHash -Algorithm SHA256 -LiteralPath $src).Hash -ne 'BC05C17A83E9699ABE9AEC1AD41C812933A2C2F6790D08C5C4F08660B9464CEE') {
    throw 'Leo video does not match the source manifest'
}
# Frame 801 (26.70 s). Exclude the UI over the far sleeve and the floor.
$filter='select=eq(n\,801),crop=320:368:440:144,drawbox=x=0:y=0:w=75:h=139:c=black:t=fill,drawbox=x=0:y=244:w=94:h=124:c=black:t=fill,drawbox=x=242:y=231:w=78:h=137:c=black:t=fill,unsharp=5:5:0.48,format=rgb24'
# Separate side-view cloth and scar swatches for the hug. Keep the
# original 368 rows intact so the standing and walking UVs stay valid.
$side='select=eq(n\,890),split=4[sleeve][knee][arm][rear];' +
      '[sleeve]crop=128:128:562:254[s];[knee]crop=128:128:566:414[k];' +
      '[arm]crop=64:64:490:324[a];[rear]crop=64:64:450:316[b];' +
      '[a][b]vstack=shortest=1[arms];[s][k][arms]hstack=inputs=3:shortest=1,unsharp=5:5:0.4,format=rgb24[details]'
$graph="[0:v]split=2[front][profile];[front]${filter},setpts=PTS-STARTPTS[base];[profile]${side};[details]setpts=PTS-STARTPTS[sideUV];[base][sideUV]vstack=shortest=1[atlas]"
& ffmpeg -v error -y -i $src -filter_complex $graph -map '[atlas]' -frames:v 1 -update 1 $Destination
if($LASTEXITCODE -or !(Test-Path -LiteralPath $Destination)){throw "Unable to create $Destination"}
