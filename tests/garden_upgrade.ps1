# Run in an x64 Visual Studio dev shell. All executables, keys and profiles
# in this simulation are isolated from the desktop and the publisher account.
# -Desktop also needs the object and resource files from a pixel build.
param([switch]$Desktop)
$ErrorActionPreference='Stop'
$base=Split-Path -Parent $PSScriptRoot
$dir=Join-Path $base ("build\update-test-"+[guid]::NewGuid().ToString('N'))
$signer=[Security.Cryptography.ECDsaCng]::new(256)
New-Item -ItemType Directory -Path "$dir\tests","$dir\src\garden" |Out-Null
Push-Location $dir
try {
    Copy-Item -LiteralPath "$PSScriptRoot\garden_update_tests.cpp" tests
    Copy-Item "$base\src\garden\*.h" src\garden
    $public=$signer.Key.Export([Security.Cryptography.CngKeyBlobFormat]::EccPublicBlob)
    $source="#pragma once`nnamespace garden::updates { inline constexpr unsigned char publicKey[]={"+($public -join ',')+"}; }"
    [IO.File]::WriteAllText("$dir\src\garden\update_key.h",$source)
    $versionHeader="$dir\src\garden\version.h"
    $original=[IO.File]::ReadAllText($versionHeader)
    $version=(@('MAJOR','MINOR','PATCH') | ForEach-Object {
        [regex]::Match($original,"#define GARDEN_$_ (\d+)").Groups[1].Value
    }) -join '.'
    foreach($tag in 'skin:Nymph','action:Gift'){
        $header=$original -replace '#define GARDEN_SHOWCASE "[^"]+"',('#define GARDEN_SHOWCASE "'+$tag+'"')
        $header=$header -replace '#define GARDEN_NOTE_1 [^\r\n]*','#define GARDEN_NOTE_1 L"Test"'
        $header=$header -replace '#define GARDEN_NOTE_2 [^\r\n]*','#define GARDEN_NOTE_2 L""'
        [IO.File]::WriteAllText($versionHeader,$header)
        cl /nologo /std:c++17 /EHsc /MT /W4 /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX tests\garden_update_tests.cpp user32.lib /Feprobe.exe
        if($LASTEXITCODE){throw 'Welcome test compile failed'}
        $size=(Get-Item probe.exe).Length
        $hash=(Get-FileHash probe.exe).Hash
        $kind=$tag.Split(':')[0]
        $data=[Text.Encoding]::UTF8.GetBytes((@('GARDENER-PIXEL-1',$version,"$size",$hash,$kind,'Test') -join "`n"))
        $signature=$signer.SignData($data,[Security.Cryptography.HashAlgorithmName]::SHA256)
        [IO.File]::WriteAllBytes("$dir\demo.update",[byte[]]($data+$signature))
        & .\probe.exe --verify demo.update probe.exe
        if($LASTEXITCODE){throw "Showcase failed for $tag"}
    }
    [IO.File]::WriteAllText($versionHeader,$original)
    cl /nologo /std:c++17 /EHsc /MT /W4 /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX tests\garden_update_tests.cpp user32.lib /Feprobe.exe
    if($LASTEXITCODE){throw 'Test compile failed'}
    $trials=@('success','success-local','success-legacy','rollback')
    if($Desktop){$trials+='EmmaWoodsPixel'}
    foreach($trial in $trials){
        $root=Join-Path $dir "$trial with spaces"
        if($trial -eq 'EmmaWoodsPixel'){$root=Join-Path $dir $trial}
        New-Item -ItemType Directory -Path "$root\updates"|Out-Null
        # The updater replaces the running filename, even when the release URL is fixed.
        $exe=switch($trial){
            'success-local' {"$root\园丁.exe"}
            'success-legacy' {"$root\GardenerPixel.exe"}
            default {"$root\Gardener.exe"}
        }
        $candidate="$root\updates\Gardener.exe"
        Copy-Item probe.exe $exe
        if($trial -eq 'EmmaWoodsPixel'){
            Copy-Item "$base\src\*.h" src
            Copy-Item "$base\src\garden\*.inl","$base\src\garden\garden_main.cpp" src\garden
            # GDI+ can create hidden windows during App construction. Bind
            # every worker to the private desktop before creating its App.
            $main="$dir\src\garden\garden_main.cpp"
            $cpp=[IO.File]::ReadAllText($main)
            if(!$cpp.Contains('App app(index);')){throw 'Cannot isolate worker desktop'}
            [IO.File]::WriteAllText($main,$cpp.Replace('App app(index);','assert(SetThreadDesktop(sandbox)); App app(index);'))
            Copy-Item "$PSScriptRoot\garden_showcase_upgrade.cpp" tests
            $header=$original -replace '#define GARDEN_MAJOR \d+','#define GARDEN_MAJOR 9999' -replace '#define GARDEN_(MINOR|PATCH) \d+','#define GARDEN_$1 0' -replace '#define GARDEN_SHOWCASE "[^"]+"','#define GARDEN_SHOWCASE "skin:Nymph"'
            [IO.File]::WriteAllText($versionHeader,$header)
            $obj='model.obj','painter.obj','pixel.obj','garden.res' | ForEach-Object {"$base\build\$_"}
            cl /nologo /std:c++17 /EHsc /MT /O2 /W4 /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS tests\garden_showcase_upgrade.cpp $obj gdiplus.lib gdi32.lib user32.lib ole32.lib shell32.lib uuid.lib comdlg32.lib "/Fe$candidate" /link /SUBSYSTEM:CONSOLE
            if($LASTEXITCODE){throw 'Desktop candidate compile failed'}
            [IO.File]::WriteAllText("$root\settings.ini","[Pet]`r`nCostume=0`r`nRoam=0`r`n")
            [IO.File]::WriteAllText("$root\updates\settings.ini","[Update]`r`nMode=2`r`n")
        }else{
            Copy-Item probe.exe $candidate
            [IO.File]::AppendAllText($candidate,'signed test payload')
        }
        $old=(Get-FileHash -LiteralPath $exe).Hash
        $new=(Get-FileHash -LiteralPath $candidate).Hash
        $size=(Get-Item -LiteralPath $candidate).Length
        $payload=[Text.Encoding]::UTF8.GetBytes((@('GARDENER-PIXEL-1','9999.0.0',"$size",$new,'skin','Test') -join "`n"))
        $signature=$signer.SignData($payload,[Security.Cryptography.HashAlgorithmName]::SHA256)
        $manifest="$root\updates\pending.update"
        [IO.File]::WriteAllBytes($manifest,[byte[]]($payload+$signature))
        if($trial -eq 'rollback'){New-Item -ItemType File "$root\fail.test"|Out-Null}
        & $exe --exercise
        if($LASTEXITCODE){throw "Cannot start $trial"}
        if($trial -eq 'EmmaWoodsPixel'){
            for($i=0;$i -lt 200 -and !(Test-Path "$root\first.ok");$i++){Start-Sleep -Milliseconds 100}
            if($i -eq 200 -or (Test-Path $manifest) -or (Get-FileHash $exe).Hash -ne $new){
                throw 'No visitor after upgrade'
            }
            & $exe
            if($LASTEXITCODE -or !(Test-Path "$root\second.ok")){throw 'Second launch failed'}
            Write-Output 'PASS: signed desktop upgrade, one visitor, no repeat, original role and XP'
            continue
        }
        for($i=0;$i -lt 150;$i++){
            if(!(Test-Path $manifest) -and ($trial -ne 'rollback' -or (Test-Path "$root\rollback.ok"))){break}
            Start-Sleep -Milliseconds 100
        }
        $expected=if($trial -eq 'rollback'){$old}else{$new}
        if($i -eq 150 -or (Get-FileHash $exe).Hash -ne $expected -or
           (Get-FileHash "$root\companion.dat").Hash -ne (Get-FileHash "$root\expected.dat").Hash){
            throw "Invalid final state in $trial"
        }
        Write-Output "PASS: $trial ($(Split-Path $exe -Leaf), separate process, replacement, save integrity)"
    }
    $passed=$true
}finally{
    Pop-Location
    $signer.Dispose()
    if($passed -and ([IO.Path]::GetDirectoryName($dir) -eq (Join-Path $base 'build')) -and
       ([IO.Path]::GetFileName($dir) -match '^update-test-[0-9a-f]{32}$')){
        Start-Sleep -Milliseconds 300
        Remove-Item -LiteralPath $dir -Recurse -Force
    }else{Write-Output "Inspect $dir"}
}
