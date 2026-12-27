# Rebuild Z-Shotcut-LF Lazarus/FPC demo.
# Usage: powershell -ExecutionPolicy Bypass -File .\build.ps1 [-Lazbuild <path-to-lazbuild.exe>]
param(
    [string]$Lazbuild = $env:LAZBUILD
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path

if (-not $Lazbuild) {
    $cmd = Get-Command lazbuild -ErrorAction SilentlyContinue
    if ($cmd) { $Lazbuild = $cmd.Source }
}
if (-not $Lazbuild -and $env:LAZARUS_DIR) {
    $guess = Join-Path $env:LAZARUS_DIR 'lazbuild.exe'
    if (Test-Path -LiteralPath $guess) { $Lazbuild = $guess }
}
if (-not $Lazbuild) {
    throw 'lazbuild not found. Install Lazarus or pass -Lazbuild <path>.'
}

$lpi = Join-Path $root 'ZShotcutLFDemo.lpi'
Write-Host "Building $lpi"
& $Lazbuild --ws=win32 --cpu=x86_64 --os=win64 $lpi
if ($LASTEXITCODE -ne 0) { throw "lazbuild failed with exit code $LASTEXITCODE" }

$exe = Join-Path $root 'bin\ZShotcutLFDemo.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "Build finished but $exe was not produced." }
Write-Host "OK: $exe"
