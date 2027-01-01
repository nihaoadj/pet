# Render silent side-by-side comparisons after scripts\build.cmd garden family.
$ErrorActionPreference='Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    $src='素材/厂长/经典/视频参考/厂长与园丁双人互动动作展示.mp4'
    $before='素材/厂长/经典/修改反馈/家人的拥抱袖口跪姿与依偎.png'
    if((Get-FileHash -LiteralPath $src -Algorithm SHA256).Hash -ne 'BC05C17A83E9699ABE9AEC1AD41C812933A2C2F6790D08C5C4F08660B9464CEE'){
        throw 'The reference video differs from the archived source'
    }
    # Use frame numbers. The container starts the video 23 ms after the audio.
    # Frame 817 in the source corresponds to frame 32 of the 60 Hz render.
    $sync='[0:v]trim=start_frame=817:end_frame=982,crop=608:608:208:30,setsar=1,settb=1/30,setpts=N[left];' +
          '[1:v]trim=start_frame=32:end_frame=362,select=not(mod(n\,2)),setsar=1,settb=1/30,setpts=N[right];' +
          '[left][right]hstack=inputs=2:shortest=1,fps=30[out]'
    & ffmpeg -v error -y -i $src -i build/gardener-hug.mp4 -filter_complex $sync -map '[out]' -an -c:v libx264 -threads 4 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart build/gardener-hug-compare.mp4
    if($LASTEXITCODE){throw 'Unable to render the side-by-side clip'}
    $marks='select=eq(n\,10)+eq(n\,39)+eq(n\,88)+eq(n\,141),scale=844:422,tile=1x4'
    & ffmpeg -v error -y -i build/gardener-hug-compare.mp4 -vf $marks -frames:v 1 -update 1 build/gardener-hug-compare.png
    if($LASTEXITCODE){throw 'Unable to render key frames'}
    # Match the crop in the supplied 150% screenshot. The large left
    # panel of the preview is drawn at source frame 904.
    $closeup='[0:v]select=eq(n\,904),crop=368:452:422:154,scale=552:678,setsar=1,setpts=PTS-STARTPTS[ref];' +
             '[1:v]crop=552:678:0:0,setsar=1[old];' +
             '[2:v]crop=368:452:214:124,scale=552:678,setsar=1[new];' +
             '[ref][old][new]hstack=inputs=3[strip]'
    & ffmpeg -v error -y -i $src -i $before -i build/gardener-hug.png -filter_complex $closeup -map '[strip]' -frames:v 1 -update 1 build/gardener-hug-details.png
    if($LASTEXITCODE){throw 'Unable to render the close-up'}
    # Frame pairs for the invitation, curl, approach, pat, hold and release.
    $hands='[0:v]select=eq(n\,10)+eq(n\,16)+eq(n\,39)+eq(n\,62)+eq(n\,88)+eq(n\,130),split[a][b];' +
           '[a]crop=296:240:if(lt(n\,3)\,134\,178):if(lt(n\,3)\,218\,if(eq(n\,5)\,176\,132))[l];' +
           '[b]crop=296:240:if(lt(n\,3)\,742\,786):if(lt(n\,3)\,218\,if(eq(n\,5)\,176\,132))[r];' +
           '[l][r]hstack=inputs=2,scale=740:300,tile=2x3:padding=6:color=0x263333[pairs]'
    & ffmpeg -v error -y -i build/gardener-hug-compare.mp4 -filter_complex $hands -map '[pairs]' -frames:v 1 -update 1 build/gardener-hug-hands.png
    if($LASTEXITCODE){throw 'Unable to render hand poses'}
} finally {
    Pop-Location
}
