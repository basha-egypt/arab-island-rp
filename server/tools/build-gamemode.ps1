# Arab Island RP - build the gamemode.
#
# Sources in gamemodes/src are UTF-8 (easy to edit in any editor). The Arab
# Island client reads server text as Windows-1256, so this script converts a
# copy of the sources to Windows-1256 and compiles that copy with pawncc.
#
# Usage (from the server folder):
#   powershell -ExecutionPolicy Bypass -File tools\build-gamemode.ps1 [-Qawno <open.mp>\qawno]

param([string]$Qawno = '')

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $Qawno) { $Qawno = Join-Path $root 'qawno' }
$src = Join-Path $root 'gamemodes\src'
$out = Join-Path $root 'gamemodes'
$pawncc = Join-Path $Qawno 'pawncc.exe'
$includes = Join-Path $Qawno 'include'

if (-not (Test-Path $pawncc)) { throw "pawncc not found: $pawncc (download the open.mp server package into this folder)" }

$build = Join-Path ([IO.Path]::GetTempPath()) ('arab_rp_build_' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $build | Out-Null

$utf8 = New-Object System.Text.UTF8Encoding($false)
$cp1256 = [Text.Encoding]::GetEncoding(1256, [Text.EncoderFallback]::ExceptionFallback, [Text.DecoderFallback]::ExceptionFallback)

try {
    Get-ChildItem $src -Recurse -File -Include *.pwn, *.inc | ForEach-Object {
        $relative = $_.FullName.Substring($src.Length).TrimStart('\')
        $target = Join-Path $build $relative
        New-Item -ItemType Directory -Force (Split-Path $target) | Out-Null
        $text = [IO.File]::ReadAllText($_.FullName, $utf8)
        try {
            [IO.File]::WriteAllBytes($target, $cp1256.GetBytes($text))
        } catch {
            throw "$relative contains a character that Windows-1256 cannot show (emoji or rare symbol). Remove it and build again."
        }
    }

    Push-Location $build
    $previous = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'   # pawncc prints warnings on stderr; only the exit code matters
    try {
        & $pawncc 'arab_rp.pwn' "-i$includes" "-i$build" "-o$(Join-Path $out 'arab_rp.amx')" '-;+' '-(+' '-d1' '-Z+' 2>&1 | ForEach-Object { "$_" }
        $code = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $previous
        Pop-Location
    }
    if ($code -ne 0) { throw "pawncc failed with exit code $code" }
    Write-Host "OK: gamemodes\arab_rp.amx"
} finally {
    Remove-Item -Recurse -Force $build -ErrorAction SilentlyContinue
}
