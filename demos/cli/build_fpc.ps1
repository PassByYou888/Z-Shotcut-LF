# Build Z-Shotcut-LF CLI demo with FPC.
# Usage: powershell -ExecutionPolicy Bypass -File .\build_fpc.ps1 [-Fpc <path-to-fpc.exe>] [-OutDir <dir>]
param(
    [string]$Fpc = $env:FPC,
    [string]$OutDir = (Join-Path $PSScriptRoot 'fpc_out')
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

if (-not $Fpc) {
    $cmd = Get-Command fpc.exe -ErrorAction SilentlyContinue
    if ($cmd) { $Fpc = $cmd.Source }
}
if (-not $Fpc -and $env:LAZARUS_DIR) {
    $guess = Join-Path $env:LAZARUS_DIR 'fpc\3.2.2\bin\x86_64-win64\fpc.exe'
    if (Test-Path -LiteralPath $guess) { $Fpc = $guess }
}
if (-not $Fpc) { throw 'fpc.exe not found. Pass -Fpc <path>.' }

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$units = Join-Path $OutDir 'units'
New-Item -ItemType Directory -Force -Path $units | Out-Null
$client = Join-Path $repo 'clients\pascal'
$src = Join-Path $PSScriptRoot 'ZShotcutLFCLI.lpr'

& $Fpc -Mdelphi -O1 "-Fu$client" "-Fu$client\lf" "-FE$OutDir" "-FU$units" $src
if ($LASTEXITCODE -ne 0) { throw "fpc failed with exit code $LASTEXITCODE" }
$exe = Join-Path $OutDir 'ZShotcutLFCLI.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "Build finished but $exe was not produced." }
Write-Host "OK: $exe"
