[CmdletBinding()]
param([switch]$InstallRust)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$packages = Join-Path $root 'toolchain\packages'
New-Item -ItemType Directory -Force $packages | Out-Null
$package = Join-Path $packages 'Microsoft.DXSDK.D3DX.9.29.952.8.zip'
if (-not (Test-Path -LiteralPath $package)) {
    Invoke-WebRequest -UseBasicParsing -Uri 'https://api.nuget.org/v3-flatcontainer/microsoft.dxsdk.d3dx/9.29.952.8/microsoft.dxsdk.d3dx.9.29.952.8.nupkg' -OutFile $package
}
if ((Get-FileHash -LiteralPath $package -Algorithm SHA256).Hash -ne 'EAD0906AE8A26C18A7525DA7490127A2110F7C58F18293738283E30E97C6EA4B') {
    throw 'DirectX package SHA256 mismatch.'
}
$d3dx = Join-Path $root 'toolchain\d3dx'
Expand-Archive -LiteralPath $package -DestinationPath $d3dx -Force
$kits = "${env:ProgramFiles(x86)}\Windows Kits\10\Lib"
$sdk = Get-ChildItem -LiteralPath $kits -Directory |
    Where-Object { $_.Name -match '^\d+\.\d+\.\d+\.\d+$' -and (Test-Path (Join-Path $_.FullName 'um\x64\d3d9.lib')) } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (-not $sdk) { throw 'A Windows SDK containing AMD64 DirectX import libraries is required.' }
$destination = Join-Path $root 'toolchain\dx9\x64'
New-Item -ItemType Directory -Force $destination | Out-Null
foreach ($name in @('d3d9.lib','dsound.lib','ddraw.lib','dxguid.lib')) {
    Copy-Item -LiteralPath (Join-Path $sdk.FullName "um\x64\$name") -Destination $destination -Force
}
Copy-Item -LiteralPath (Join-Path $d3dx 'build\native\release\lib\x64\d3dx9.lib') -Destination $destination -Force
Write-Host 'Prepared pinned D3DX9 headers, AMD64 import libraries and Microsoft runtime DLLs.'
& python -I -B (Join-Path $PSScriptRoot 'setup_mfc.py')
if ($LASTEXITCODE) { throw 'Pinned AMD64 ATL/MFC setup failed.' }
if ($InstallRust) {
    $rustupHome = Join-Path $root 'toolchain\rustup'
    $cargoHome = Join-Path $root 'toolchain\cargo'
    $installer = Join-Path $packages 'rustup-init.exe'
    $url = 'https://static.rust-lang.org/rustup/archive/1.28.2/x86_64-pc-windows-msvc/rustup-init.exe'
    if (-not (Test-Path -LiteralPath $installer)) { Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $installer }
    $published = '88d8258dcf6ae4f7a80c7d1088e1f36fa7025a1cfd1343731b4ee6f385121fc0'
    if ((Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash -ne $published) { throw 'rustup SHA256 mismatch.' }
    $oldRustup = $env:RUSTUP_HOME
    $oldCargo = $env:CARGO_HOME
    try {
        $env:RUSTUP_HOME = $rustupHome
        $env:CARGO_HOME = $cargoHome
        & $installer -y --no-modify-path --profile minimal --default-host x86_64-pc-windows-msvc --default-toolchain stable
        if ($LASTEXITCODE) { throw 'Portable Rust setup failed.' }
    } finally { $env:RUSTUP_HOME=$oldRustup; $env:CARGO_HOME=$oldCargo }
}
