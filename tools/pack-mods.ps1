# Arab Island RP - pack mods/vehicles, skins, anims and graphics into mods.img (GTA IMG v2).
#
# The Android client loads texdb/mods.img after GTA's own archives, so a file
# here replaces the original model with the same name (e.g. premier.dff +
# premier.txd replace the Premier). Names must be at most 23 characters.
#
# Usage:  powershell -ExecutionPolicy Bypass -File tools\pack-mods.ps1 [-Out dist\mods.img]
# Exit code 0 with "NO_MODS" printed when there is nothing to pack.

param([string]$Out = (Join-Path (Split-Path -Parent $PSScriptRoot) 'dist\mods.img'))

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$sources = @('mods\vehicles', 'mods\skins', 'mods\anims') | ForEach-Object { Join-Path $root $_ } | Where-Object { Test-Path $_ }
$allowed = '.dff', '.txd', '.col', '.ifp'

$files = @($sources | ForEach-Object { Get-ChildItem $_ -File -Recurse } | Where-Object { $allowed -contains $_.Extension.ToLower() })
if ($files.Count -eq 0) { Write-Host 'NO_MODS'; exit 0 }

# validate names (IMG directory entries hold 24 bytes including the terminator)
$seen = @{}
foreach ($f in $files) {
    $name = $f.Name.ToLower()
    if ($name.Length -gt 23) { throw "File name too long (max 23 chars): $($f.Name)" }
    if ($name -notmatch '^[a-z0-9_\-\.]+$') { throw "Use only English letters, digits, _ - . in mod file names: $($f.Name)" }
    if ($seen.ContainsKey($name)) { throw "Duplicate mod file: $($f.Name)" }
    $seen[$name] = $true
}

$sector = 2048
$count = $files.Count
$dirBytes = 8 + 32 * $count
$offset = [int][Math]::Ceiling($dirBytes / $sector)

New-Item -ItemType Directory -Force (Split-Path $Out) | Out-Null
$stream = [IO.File]::Open($Out, 'Create', 'Write')
try {
    $writer = New-Object IO.BinaryWriter($stream)
    $writer.Write([Text.Encoding]::ASCII.GetBytes('VER2'))
    $writer.Write([uint32]$count)

    $layout = @()
    foreach ($f in $files) {
        $sectors = [int][Math]::Ceiling($f.Length / $sector)
        if ($sectors -gt 65535) { throw "File too large for IMG: $($f.Name)" }
        $nameBytes = New-Object byte[] 24
        $ascii = [Text.Encoding]::ASCII.GetBytes($f.Name.ToLower())
        [Array]::Copy($ascii, $nameBytes, $ascii.Length)
        $writer.Write([uint32]$offset)
        $writer.Write([uint16]$sectors)
        $writer.Write([uint16]0)
        $writer.Write($nameBytes)
        $layout += [pscustomobject]@{ File = $f; Offset = $offset }
        $offset += $sectors
    }

    foreach ($item in $layout) {
        $stream.Position = [int64]$item.Offset * $sector
        $bytes = [IO.File]::ReadAllBytes($item.File.FullName)
        $writer.Write($bytes)
    }
    # pad the last sector
    $end = [int64]$offset * $sector
    if ($stream.Length -lt $end) { $stream.SetLength($end) }
    $writer.Flush()
} finally {
    $stream.Dispose()
}
Write-Host "OK: $Out ($count files, $([Math]::Round((Get-Item $Out).Length / 1MB, 2)) MB)"
