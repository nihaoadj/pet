#requires -Version 5.1
# Windows CNG holds the signing key in the current publisher account.
[CmdletBinding()]
param(
    [ValidatePattern('^(0|[1-9]\d{0,3})\.(0|[1-9]\d{0,3})\.(0|[1-9]\d{0,3})$')][string]$Version,
    [ValidateSet('general','skin','action')][string]$Feature='general',
    [ValidatePattern('^[A-Za-z][A-Za-z0-9]{0,39}$')][string]$Showcase,
    [string[]]$Notes=@('Maintenance'),
    [switch]$InitializeKey,
    [switch]$UseBuilt,
    [switch]$Publish
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$keyName='GardenerPixel.Release.v1'
$repo='nihaoadj/pet'
$header=Join-Path $root 'src\garden\update_key.h'
$encoding=[Text.UTF8Encoding]::new($false)
if($InitializeKey){
    if(Test-Path $header){throw 'A public key already exists. Do not rotate it without a migration release.'}
    if(![Security.Cryptography.CngKey]::Exists($keyName)){
        $created=[Security.Cryptography.CngKey]::Create([Security.Cryptography.CngAlgorithm]::ECDsaP256,$keyName)
        $created.Dispose()
    }
}
$key=[Security.Cryptography.CngKey]::Open($keyName)
$public=$key.Export([Security.Cryptography.CngKeyBlobFormat]::EccPublicBlob)
$source="#pragma once`nnamespace garden::updates { inline constexpr unsigned char publicKey[]={"+($public -join ',')+"}; }`n"
if($InitializeKey){[IO.File]::WriteAllText($header,$source,$encoding);$key.Dispose();return}
if(([IO.File]::ReadAllText($header) -replace "`r","") -ne $source){throw 'Wrong signing account or public key.'}
if(!$Version -or $Notes.Count -notin 1,2){throw 'Supply -Version x.y.z and one or two short notes.'}
$Feature=$Feature.ToLowerInvariant()
if(($Feature -eq 'general') -ne (!$Showcase)){
    throw 'Use -Feature skin -Showcase Tulip or -Feature action -Showcase Gift. Omit -Showcase for general.'
}
$demo=if($Showcase){"${Feature}:$Showcase"}else{'general'}
foreach($note in $Notes){if(!$note.Trim() -or $note.Length -gt 17 -or $note -match '[\x00-\x1F]'){throw 'Each note must contain 1..17 printable characters.'}}
Push-Location $root
try{
    if(!$UseBuilt){
        $v=$Version.Split('.')
        $path=Join-Path $root 'src\garden\version.h'
        $text=[IO.File]::ReadAllText($path)
        $text=$text -replace '#define GARDEN_SHOWCASE "[^"]+"',('#define GARDEN_SHOWCASE "'+$demo+'"')
        $text=$text -replace '#define GARDEN_BUILD \d+','#define GARDEN_BUILD 0'
        # Keep the offline release card in sync with the two signed notes.
        foreach($i in 0,1){
            $macro='GARDEN_NOTE_'+($i+1)
            $note=([string]$Notes[$i]).Replace('\','\\').Replace('"','\"').Replace('$','$$')
            $text=$text -replace "#define $macro [^\r\n]*",('#define '+$macro+' L"'+$note+'"')
        }
        foreach($i in 0..2){
            $macro=@('MAJOR','MINOR','PATCH')[$i]
            $text=$text -replace "#define GARDEN_$macro \d+","#define GARDEN_$macro $($v[$i])"
        }
        [IO.File]::WriteAllText($path,$text,$encoding)
        & .\scripts\build.cmd garden stage
        if($LASTEXITCODE){throw 'Build or tests failed'}
    }
    $exe=Get-Item -LiteralPath 'build\Gardener.exe'
    if($exe.VersionInfo.Comments -cne $demo){throw 'Showcase does not match the built EXE. Rebuild with the intended feature and target.'}
    if($exe.VersionInfo.ProductVersion -ne $Version -or $exe.VersionInfo.OriginalFilename -ne 'Gardener.exe' -or $exe.VersionInfo.ProductName -ne 'Gardener' -or $exe.Length -gt 67108864){throw 'Unexpected version or executable'}
    $dir=Join-Path $root "build\releases\v$Version"
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    $asset=Join-Path $dir 'Gardener.exe'
    Copy-Item -LiteralPath $exe.FullName -Destination $asset
    $sha=(Get-FileHash -LiteralPath $asset -Algorithm SHA256).Hash
    $body=$encoding.GetBytes((@('GARDENER-PIXEL-1',$Version,"$($exe.Length)",$sha,$Feature)+$Notes -join "`n"))
    $signer=[Security.Cryptography.ECDsaCng]::new($key)
    try{$sig=$signer.SignData($body,[Security.Cryptography.HashAlgorithmName]::SHA256)}
    finally{$signer.Dispose()}
    if($sig.Length -ne 64){throw 'Signature format mismatch'}
    $manifest=Join-Path $dir 'gardener.update'
    [IO.File]::WriteAllBytes($manifest,[byte[]]($body+$sig))
    & .\build\garden_update_tests.exe --verify $manifest $asset
    if($LASTEXITCODE){throw 'The client rejected the signed release.'}
    Write-Output "Signed v$Version in $dir ($sha)"
    if($Publish){
        # v1.2.0 and v1.2.1 always request this exact URL. Both names serve one signed build.
        $legacy=Join-Path $dir 'GardenerPixel.exe'
        $download="https://github.com/$repo/releases/download/v$Version/Gardener.exe"
        $description="[下载 Gardener.exe]($download)`n`n"+($Notes -join "`n")
        [IO.File]::Copy($asset,$legacy,$false)
        try{
            & gh release create "v$Version" $asset "$legacy#旧版自动更新专用" $manifest --repo $repo --title "Gardener v$Version" --notes $description --latest
            if($LASTEXITCODE){throw 'Release upload failed'}
        }finally{Remove-Item -LiteralPath $legacy}
    }
}finally{Pop-Location;$key.Dispose()}
