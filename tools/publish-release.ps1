# Arab Island RP - build everything and publish a GitHub release.
#
#   powershell -ExecutionPolicy Bypass -File tools\publish-release.ps1 `
#       -Version 1.0.0 -Apk C:\path\ArabIslandRP.apk -Qawno C:\path\open.mp\qawno
#
# Produces dist\ with:
#   ArabIslandRP.apk      the Android client (built locally from the private client source)
#   arab-rp-server.zip    compiled gamemode + sources + example config
#   mods.img              only when mods/vehicles or mods/skins contain files
#   manifest.json         read by the app: newest APK and the official mods.img (+ SHA-256)
# then creates the release v<Version> with gh (requires `gh auth login`).

param(
    [Parameter(Mandatory = $true)][string]$Version,
    [Parameter(Mandatory = $true)][string]$Apk,
    [Parameter(Mandatory = $true)][string]$Qawno,
    [string]$Repo = 'basha-egypt/arab-island-rp',
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dist = Join-Path $root 'dist'
$tag = "v$Version"
$base = "https://github.com/$Repo/releases/download/$tag"

function Sha256($path) { (Get-FileHash $path -Algorithm SHA256).Hash.ToLower() }

if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }
New-Item -ItemType Directory -Force $dist | Out-Null

# 1) gamemode
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root 'server\tools\build-gamemode.ps1') -Qawno $Qawno
if ($LASTEXITCODE -ne 0) { throw 'gamemode build failed' }

# 2) server package
$stage = Join-Path ([IO.Path]::GetTempPath()) ('arab_srv_' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force "$stage\gamemodes", "$stage\tools", "$stage\scriptfiles" | Out-Null
Copy-Item (Join-Path $root 'server\gamemodes\arab_rp.amx') "$stage\gamemodes\"
Copy-Item (Join-Path $root 'server\gamemodes\src') "$stage\gamemodes\" -Recurse
Copy-Item (Join-Path $root 'server\tools\build-gamemode.ps1') "$stage\tools\"
Copy-Item (Join-Path $root 'server\config.example.json') "$stage\config.json"
Copy-Item (Join-Path $root 'server\README.md') "$stage\" -ErrorAction SilentlyContinue
Compress-Archive -Path "$stage\*" -DestinationPath (Join-Path $dist 'arab-rp-server.zip') -Force
Remove-Item -Recurse -Force $stage

# 3) mods
$modsOut = Join-Path $dist 'mods.img'
$packResult = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root 'tools\pack-mods.ps1') -Out $modsOut
if ($LASTEXITCODE -ne 0) { throw 'mods packing failed' }
$hasMods = Test-Path $modsOut

# 4) apk + version info
$apkOut = Join-Path $dist 'ArabIslandRP.apk'
Copy-Item $Apk $apkOut
$aapt = Get-ChildItem "$env:LOCALAPPDATA\Android\Sdk\build-tools\*\aapt.exe" -ErrorAction SilentlyContinue | Sort-Object FullName -Descending | Select-Object -First 1
if (-not $aapt) { throw 'aapt not found (Android SDK build-tools)' }
$badging = & $aapt.FullName dump badging $apkOut 2>$null | Select-Object -First 1
if ($badging -notmatch "versionCode='(\d+)' versionName='([^']*)'") { throw 'cannot read APK version' }
$versionCode = [int]$matches[1]; $versionName = $matches[2]

# 5) manifest
$manifest = [ordered]@{
    version   = $Version
    published = (Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ')
    apk       = [ordered]@{
        versionCode = $versionCode; versionName = $versionName
        url = "$base/ArabIslandRP.apk"; sha256 = (Sha256 $apkOut); size = (Get-Item $apkOut).Length
    }
    server    = [ordered]@{ url = "$base/arab-rp-server.zip"; sha256 = (Sha256 (Join-Path $dist 'arab-rp-server.zip')) }
}
if ($hasMods) {
    $manifest.mods = [ordered]@{ url = "$base/mods.img"; sha256 = (Sha256 $modsOut); size = (Get-Item $modsOut).Length }
}
($manifest | ConvertTo-Json -Depth 5) | Out-File (Join-Path $dist 'manifest.json') -Encoding ascii

Write-Host "dist ready:"; Get-ChildItem $dist | ForEach-Object { Write-Host ("  {0,-22} {1,10:N0} bytes" -f $_.Name, $_.Length) }
if ($DryRun) { Write-Host 'DryRun: release not created.'; exit 0 }

# 6) GitHub release
$notes = @"
## Arab Island RP $Version

**للاعبين:** نزّل ArabIslandRP.apk وثبّته على هاتفك. يحمّل التطبيق ملفات اللعبة والمودات تلقائيًا.

**لصاحب الخادم:** يحتوي arab-rp-server.zip على سكربت الخادم الجاهز ومصادره.

يستخدم التطبيق manifest.json لمعرفة التحديثات والمودات الجديدة تلقائيًا، ولا يسمح باللعب قبل التحديث.
"@
$assets = Get-ChildItem $dist | ForEach-Object { $_.FullName }
& gh release create $tag @assets --repo $Repo --title "Arab Island RP $Version" --notes $notes
if ($LASTEXITCODE -ne 0) { throw 'gh release create failed' }
Write-Host "Published: https://github.com/$Repo/releases/tag/$tag"
