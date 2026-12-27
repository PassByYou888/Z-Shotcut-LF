# Build Z-Shotcut-LF CLI demo with Delphi (dcc64).
# Usage: powershell -ExecutionPolicy Bypass -File .\build_delphi.ps1 [-DelphiBin <dir>] [-OutDir <dir>]
param(
    [string]$DelphiBin = $env:DELPHI_BIN,
    [string]$OutDir = (Join-Path $PSScriptRoot 'delphi_out')
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

if (-not $DelphiBin) {
    $pf86 = ${env:ProgramFiles(x86)}
    $candidates = @()
    if ($pf86) {
        foreach ($v in @('21.0', '22.0', '23.0')) {
            $candidates += (Join-Path $pf86 "Embarcadero\Studio\$v\bin")
        }
    }
    foreach ($c in $candidates) {
        if (Test-Path -LiteralPath (Join-Path $c 'dcc64.exe')) { $DelphiBin = $c; break }
    }
}
if (-not $DelphiBin -or -not (Test-Path -LiteralPath (Join-Path $DelphiBin 'rsvars.bat'))) {
    throw 'Delphi bin directory not found. Pass -DelphiBin <dir containing rsvars.bat>.'
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$rsvars = Join-Path $DelphiBin 'rsvars.bat'
$dcc = Join-Path $DelphiBin 'dcc64.exe'
$libRoot = Split-Path -Parent $DelphiBin
$lib64 = Join-Path $libRoot 'lib\win64\release'
$psdk = Join-Path $lib64 'psdk'
$src = Join-Path $PSScriptRoot 'ZShotcutLFCLI.dpr'
$client = Join-Path $repo 'clients\pascal'

$cmd = @"
call "$rsvars" >nul
"$dcc" -B -Q -NS"System;System.Win;Winapi;Data;Xml;Vcl" -U"$client;$client\lf" -U"$lib64" -U"$psdk" -E"$OutDir" -N"$OutDir" "$src"
"@
$tmp = Join-Path $OutDir 'build_delphi_tmp.bat'
Set-Content -LiteralPath $tmp -Value $cmd -Encoding ASCII
& cmd.exe /c "`"$tmp`""
$code = $LASTEXITCODE
Remove-Item -LiteralPath $tmp -ErrorAction SilentlyContinue
if ($code -ne 0) { throw "dcc64 failed with exit code $code" }
$exe = Join-Path $OutDir 'ZShotcutLFCLI.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "Build finished but $exe was not produced." }
Write-Host "OK: $exe"
